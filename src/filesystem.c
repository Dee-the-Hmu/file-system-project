/*
handles CRUD 
*/

#include "filesystem.h"
#include <stdbool.h>
#include <string.h> //for strcpy 
#include <stdio.h> 
#include <limits.h> //for short file size overflow
#include <stdlib.h> // for exit()

// maintain the information for a Single OPEN file
struct open_file_state {
    bool is_open;
    int directory_sector_number;
    int directory_entry_index;
    enum access_mode access_mode;
    int current_position;
    char filename[9]; 
};


static bool dir_name_already_exists(const char *name); 
static int rollback_inserted_sectors(int freed_count, const int freed_sectors[]);
static int find_or_extend_directory_entry(int *entry_sector, int *entry_index);
static int find_entry_with_name(const char *name, int *found_sector, int *found_dir_entry_index);

static int current_directory = 0; // set to the root

//creates one open-file state variable and initializes every field
static struct open_file_state open_file_state = {
    .is_open = false,
    .directory_sector_number = -1,
    .directory_entry_index = -1,
    .access_mode = '\0',
    .current_position = 0, 
    .filename = ""
};


/*
init
- call init disk (which init the root directory, builds the free-sector linked list)
- set current_directory
*/
void init_filesystem(void){
    if (init_disk() != 0){
        printf("Filesystem initialization failed\n");
        exit(EXIT_FAILURE);
    }
    current_directory = 0; 
    open_file_state.is_open = false; 
}


/*
Create a subdirectory = CREATE D name command 
- check if the name already exists or not in the cur directory
- case a and b inside the helper (find_or_extend_directory_entry(&entry_sector, &entry_index)

- case c: if free = 0, extend (extends the directory)
        - extension_sector = remove_free_sector (to extend the current directory)
        - call init_directory(extension_sector)
        - link the extended sector directory to the current directory
            - sector[cur_directory].directory.frwd = extension sector
            - sector[extension_sector].directory.back = cur_directory; 
        
        - new_subdirectory_number = remove_free_sector 
        - call init_directory(new_subdirectory_number) (check for erorrs)
        - update the extension sector directory
            -at sector[extension_sector].directory.dir[dir_entry_index]
                - type = 'D'
                - strcpy the name 
                - link = new_subdirectory_number
                - size = 0
            - update the extension sector free block 
                - sector[extension_sector].directory.free--; 

- return -1 failure
        0 success
*/
int create_directory(const char *name){
    if (name == NULL || name[0] == '\0' || strlen(name) > 8)
        return -1; 
    if (dir_name_already_exists(name))
        return -1; 
    
    int entry_sector; 
    int entry_index;

    // get a free sector number of the subdirectory
    int subdirectory_sector_number = remove_free_sector();

    // clean up if error
    if (subdirectory_sector_number == -1){
        return -1; 
    }
    // allocate and init the new subdirectory
    if( init_directory(subdirectory_sector_number) != 0){
        insert_free_sector(subdirectory_sector_number);
        return -1; 
    }

    // find a 'F' directory entry index (extend the current directory if needed)
    if (find_or_extend_directory_entry(&entry_sector, &entry_index) != 0){
        insert_free_sector(subdirectory_sector_number);
        return -1; 
    }

    // update the parent directory
    sector[entry_sector].directory.dir[entry_index].type = 'D';
    strcpy(sector[entry_sector].directory.dir[entry_index].name, name); 
    sector[entry_sector].directory.dir[entry_index].link = subdirectory_sector_number; 
    sector[entry_sector].directory.dir[entry_index].size = 0; 

    // update the parent directory's free count
    sector[entry_sector].directory.free--;

    return 0; 
}


/*
Create File 
- validate the name 
- call find_or_extend_directory_entry and get the entry sector number and the entry index for the new file to go in
- link / update the parent directory 
- update the parent's free count

- return -1 failure
        0 success
*/
int create_file(const char *name){
    if (name == NULL || name[0] == '\0' || strlen(name) > 8)
        return -1; 
    if (dir_name_already_exists(name))
        return -1; 

    int entry_sector;
    int entry_index;

    if (find_or_extend_directory_entry(&entry_sector, &entry_index) != 0){
        return -1; 
    }

    // update the parent directory
    sector[entry_sector].directory.dir[entry_index].type = 'U'; // regular file
    strcpy(sector[entry_sector].directory.dir[entry_index].name, name); 
    sector[entry_sector].directory.dir[entry_index].link = 0; // no data sector yet until WRITE 
    sector[entry_sector].directory.dir[entry_index].size = 0; 

    // update the parent directory's free count
    sector[entry_sector].directory.free--;

    return 0; //success
}


/*
open file 
    - if a file is already open, return -1 (can't open more than 1 file)
    - validate the file name 
    - validate the access mode
    - searches for the file with name
    - update the open_file_state
*/
int open_file(const char *name, enum access_mode access_mode){
    // validate
    if(open_file_state.is_open)
        return -1; 
    if (name == NULL || name[0] == '\0' || strlen(name) > 8)
        return -1;  
    if (access_mode != MODE_INPUT &&
        access_mode != MODE_OUTPUT &&
        access_mode != MODE_UPDATE){
            return -1; 
        }
    
    // searches for the file
    int sector_number = -1; //directory sector number 
    int entry_index = -1; //file's index

    int cur_dir = current_directory;

    while(true){
        // searches for the file in the current directory's dir[25] entries
        for(int i = 0; i < 25; i++){
            //U = a regular file
            if (sector[cur_dir].directory.dir[i].type == 'U' && 
                strcmp(sector[cur_dir].directory.dir[i].name, name) == 0){ 
                sector_number = cur_dir;
                entry_index = i; 
                break; 
            }
        }
        if (entry_index != -1){
            break; 
        }
        // if the cur_directory extends to another sector, search there as well 
        int next = sector[cur_dir].directory.frwd;
        if (next == 0 || next == -1){
            break;
        }
        cur_dir = next; 
    }

    //if did not find the file, error
    if (entry_index == -1){
        return -1; 
    }

    // update the open_file_state
    open_file_state.is_open = true; 
    open_file_state.directory_sector_number = sector_number;
    open_file_state.directory_entry_index = entry_index; 
    open_file_state.access_mode = access_mode; 
    strcpy(open_file_state.filename, name); 

    //O = program write to the file --> current_position = the end of the file
    if (access_mode == MODE_OUTPUT){ 
        open_file_state.current_position = sector[sector_number].directory.dir[entry_index].size;
    }
    else{ // I = program read from the file, U = update starts at position 0
        open_file_state.current_position = 0; 
    }
    
    return 0; 
}


/*
Close file
- check if a file is open
- close (reset the open_file_state)

return -1 (no opened file)
    0 success
*/
int close_file(void){
    if (!open_file_state.is_open)
        return -1; 
    
    // close / reset 
    open_file_state.is_open = false;
    open_file_state.directory_sector_number = -1;
    open_file_state.directory_entry_index = -1;
    open_file_state.access_mode = '\0';
    open_file_state.current_position = 0;
    open_file_state.filename[0] = '\0';

    return 0;
}


/* 
Write File 
* only 1 file is opened at a time * 
- validate whether a file is open, its access_mode must be 'I' or 'U'
- validate input data and bytes_to_write
- check the directory.dir[open_file_state.directory_entry_index].link 
    - case 1 if link is 0
        allocate the first data sector - use remove_free_sector
    - case 2 else
        while link != 0 
            follow the link and go to sector[link] and 
            follow the sector[link].data.frwd containing current_position

    - if the current data can't fit into there (check with 504 - current_position < bytes_to_write)
        - allocate more data sectors (extends the file)
    - insert data at the current_position
    - update the file's size and link ptrs

    
*/
int write_file(const char *data, int bytes_to_write){
    //validate
    if (!open_file_state.is_open || 
        (open_file_state.access_mode != MODE_OUTPUT &&
        open_file_state.access_mode != MODE_UPDATE)){
            return -1; 
        }
    if (data == NULL || bytes_to_write < 0)
        return -1; 
    if (bytes_to_write == 0)
        return 0; 

    int dir_sector_number = open_file_state.directory_sector_number;
    int entry_index = open_file_state.directory_entry_index;

    // validate open_file_state
    if (dir_sector_number < 0 || dir_sector_number >= NUM_SECTORS || 
        entry_index < 0 || entry_index >= 25){
            return -1; 
    }
    if (sector[dir_sector_number].directory.dir[entry_index].type != 'U')
        return -1; 
    if (bytes_to_write > SHRT_MAX - open_file_state.current_position)
        return -1; 
    

    int link_sector_number = sector[dir_sector_number].directory.dir[entry_index].link;
    if (link_sector_number < 0 || link_sector_number >= NUM_SECTORS)
        return -1;

    int data_sector_number = -1; 
    int byte_offset = 0;  
    int first_new_sector = 0; 

    /*
    case 1: no data sector yet -> allocate the first data sector 
    - get a new sector number (use remove_free_sector)
    - init a data sector with that sector number
    - update the current directory's link = to that data sector
    */

    if (link_sector_number == 0){
        //allocate first sector number 
        data_sector_number = remove_free_sector();

        if (data_sector_number == -1)
            return -1; 
        
        //make/init a data sector at that sector number
        if (init_data_sector(data_sector_number, 0) != 0){
            insert_free_sector(data_sector_number); 
            return -1; 
        }

        first_new_sector = data_sector_number; 

        // the directory entry’s link is set when the file had no previous data sector
        sector[dir_sector_number].directory.dir[entry_index].link = first_new_sector; 
    }
    /*
    case 2: current directory has ptr/link to a data sector(s)-> go to the first data sector 
    - will write to the file at the current_position 
        - track where to write using the current_position 
            1 data sector accepts 504 bytes data
                e.g. current position 600 
                600 / 504 = 1 link to follow 
                600 % 504 = 96 byte offset in the 2nd sector (write at position 96)
        - see if that data sector also extends to other data sectors using data.frwdf
        - go to the "current_position" byte location to write there

    */
  
    else if (link_sector_number != 0) {
        // first data sector
        data_sector_number = link_sector_number; 

        // track where to write using the current_position 
        int num_sector_to_travel_to = open_file_state.current_position / 504;

        for(int i = 0; i < num_sector_to_travel_to; i++){
            int next_sector = sector[data_sector_number].data.frwdf;
            if (next_sector < 0 || next_sector >= NUM_SECTORS)
                return -1; 

            // handle the current_position exactly at = 504 case (we need to travel a sector but frwdf is 0 --> meaning we need to allocate a new data sector)
            if (next_sector == 0){
                byte_offset = 504; //we are at the boundary (allocate a new data sector)
                break; 
            }
            data_sector_number = next_sector; 
        }       
        
        // if not edge case (update where to write)
        if (byte_offset != 504){
            byte_offset = open_file_state.current_position % 504; 
        }
    }

    /*
    now, we have 
    - data_sector_number to write the data to 
    - byte_offset = the position to start writing 
    */

    /*
    for both cases, check if we have enough space to write the data into 
        - size_left = size left in the current data sector 
        - size_left += size left in the other data sector that the current data sectors it extends to 
        - if size_left < bytes_to_write --> allocate more data sectors 
        - calculate how many extra data sectors we need
    */
    int size_left_of_current_data_sector = 504 - byte_offset;

    
    int last_existing_data_sector_number = data_sector_number; 
    int scanned_data_sectors = 0;

    // size_left += size left in the other data sector that the current data sectors it extends to 
    while (sector[last_existing_data_sector_number].data.frwdf != 0){

        if (scanned_data_sectors++ >= NUM_SECTORS)
            return -1; 

        int next_sector = sector[last_existing_data_sector_number].data.frwdf;

        if (next_sector < 1 || next_sector >= NUM_SECTORS)
            return -1;
        
        last_existing_data_sector_number = next_sector; 
        size_left_of_current_data_sector += 504; 
    }

    // if size_left < bytes_to_write --> allocate more data sectors 
    int num_extra_data_sectors = 0;

    // calculate how many extra data sectors we need
    if (bytes_to_write > size_left_of_current_data_sector) {
        int remaining_bytes_to_write = bytes_to_write - size_left_of_current_data_sector; 
        num_extra_data_sectors = (remaining_bytes_to_write + 503) / 504; // + 503 ceiling division 
    }

    // new data sectors must be appended after the last existing sector 
    int previous_sector = last_existing_data_sector_number; 

    // allocate new data sectors 
    while (num_extra_data_sectors > 0){
        int new_data_sector_number = remove_free_sector(); 

        // clean up if error
        if (new_data_sector_number == -1){
            // clean up all allocated sectors if there are any
            int current = first_new_sector; 
            while (current != 0){
                int next = sector[current].data.frwdf; 
                insert_free_sector(current);
                current = next; 
            }
            // since we created new sector and changed the link to the new data sector number (redo that)
            if (link_sector_number == 0){
                sector[dir_sector_number].directory.dir[entry_index].link = 0; 
            }
            else {
                sector[last_existing_data_sector_number].data.frwdf = 0;
            }
            return -1; 
        }

        //no error -> init data sector - using that data sector number 
        // if error, clean up 
        if (init_data_sector(new_data_sector_number, previous_sector) != 0){
            insert_free_sector(new_data_sector_number);

            // clean up all allocated sectors if there are any
            int current = first_new_sector; 
            while (current != 0){
                int next = sector[current].data.frwdf; 
                insert_free_sector(current);
                current = next; 
            }
            // we created new sector and changed the link to the new data sector number (redo that)
            if (link_sector_number == 0){
                sector[dir_sector_number].directory.dir[entry_index].link = 0; 
            }
            else {
                sector[last_existing_data_sector_number].data.frwdf = 0;
            }
            return -1; 
        }

        // no error -> connect with the previous_sector's frwd 
        if (previous_sector != 0){
            sector[previous_sector].data.frwdf = new_data_sector_number; 
        }
        

        //records the first new sector allocated 
        // so that if something fails along the way, we can clean up starting from here 
        if (first_new_sector == 0){
            first_new_sector = new_data_sector_number; 
        }
        previous_sector = new_data_sector_number; 
        num_extra_data_sectors--; 
    }

    /*
    now, we have 
    - data_sector_number to write the data to and 
    - byte_offset = the position to start writing at that data sector number
    - all new sectors needed to fit the data are also allocated
    - previous_sector = last allocated sector
    - first_new_sector = first newly alloacted sector (to clean up if any error)
    */

    /*
    write to the file 
        - write the first chunk (first data sector)
            - calculate if the first chunk can fit all the data or 
            - calculate how many bytes we can write to the first chunk 
            - use memcpy to write the first chunk 
            - update the data_offset (where to copy from the data to the file)
            - remaining bytes = byte to write - bytes wrote to the first data sector
        - if there are remaining bytes_to_write to the file  (remaining allocated data sectors)
            - write 504 bytes to each 'frwdf' sector until the last chunk 
            - update the data_offset
            - update the remaining bytes
        - update the current open_file_state.current_position with the size of the data 
        - update the directory's entry dir[entry_index].size 
    */
    int first_chunk_bytes = 504 - byte_offset; 
    if (first_chunk_bytes > bytes_to_write){
        first_chunk_bytes = bytes_to_write; 
    }    
    memcpy(sector[data_sector_number].data.userdata + byte_offset, data, first_chunk_bytes);

    // write the remaining chunk (each chunk 504 bytes unless its the final chunk)
    int remaining_bytes = bytes_to_write - first_chunk_bytes; 
    int data_offset = first_chunk_bytes;

    while (remaining_bytes > 0){
        data_sector_number = sector[data_sector_number].data.frwdf;
        int cur_chunk_bytes = (remaining_bytes < 504) ? remaining_bytes : 504; 

        memcpy(sector[data_sector_number].data.userdata, data + data_offset, cur_chunk_bytes);

        data_offset += cur_chunk_bytes; 
        remaining_bytes -=  cur_chunk_bytes; 
    }

    // update the open_file_state
    open_file_state.current_position += bytes_to_write; 

    // update the directory entry's file size 
    if(open_file_state.current_position > sector[dir_sector_number].directory.dir[entry_index].size){
        sector[dir_sector_number].directory.dir[entry_index].size = open_file_state.current_position; 
    }
    return 0; 
}
    
        



/*
Delete (a file or a subdirectory)
- validate the name
- check if it is a file or a directory -- using the current_directory 
    - iterate thru all the subdirectories and each directory entry inside them and compare the name 
    - if found check the type if 'U' = regular file, 'D' = directory 

- case 1: for a regular file
    - check if the file is open -> can't delete an open file 
    - start the at directory.link (first data sector)
    - add the current sector number back to the free list 
    - go to the data_sector_number.frwdf until frwdf != 0
    - update 
        the directory.dir[i].type = 'F' (unused)
        increment the directory.free++
    
- case 2: for a directory
    - make sure all its dir[25] entries are 'F' (not used)
    - if the directory extends with frwd, make sure all of their entries dir[25].type = 'F'
    - update 
        the directory.dir[i].type = 'F' (unused)
        increment the directory.free++

return 0 success
    -1 error can't delte
    -2 error (broken/corrupted link/frwdf chain)
    -3 directory not empty (cannot be deleted)
- 
*/
int delete_entry(const char *name) {
   if (name == NULL || name[0] == '\0' || strlen(name) > 8)
       return -1;

    int found_sector; 
    int found_dir_entry_index; 

    // for rollback (if inserting the sector numbers to the free_list fails in the middle)
    int freed_sectors[NUM_SECTORS]; 
    int freed_count = 0; 

    int result = find_entry_with_name(name, &found_sector, &found_dir_entry_index);  // pass the address with & 
    if (result != 0){
        return result; 
    }

    bool is_a_file = false; 
    char type = sector[found_sector].directory.dir[found_dir_entry_index].type;
    if(type == 'U')
        is_a_file = true; 
    else if (type == 'D') 
        is_a_file = false; 
    else //'F' or invalid type 
        return -1; 
    
    // case 1: for a regular file
    if (is_a_file){
        // if the file is open, cannot delete
        if (open_file_state.is_open && strcmp(open_file_state.filename, name) == 0 &&
            open_file_state.directory_sector_number == found_sector &&
            open_file_state.directory_entry_index == found_dir_entry_index
        )
            return -1; 

        // use a counter to avoid the cycle (can loop forever if frwd contains a cycle)
        int scanned_file_sectors = 0; 

        // first data sector 
        int data_sector_number = sector[found_sector].directory.dir[found_dir_entry_index].link;

        // validate the current file size 
        int file_size = sector[found_sector].directory.dir[found_dir_entry_index].size; 
        if (file_size < 0 ||
            (file_size == 0 && data_sector_number != 0) ||
            (file_size > 0 && data_sector_number == 0)) {
            return -2;
        }

        // add the data sector numbers to the free list
        while (data_sector_number != 0){

            // check the scanned sectors 
            if (scanned_file_sectors++ >= NUM_SECTORS){
                rollback_inserted_sectors(freed_count, freed_sectors); 
                return -2; 
            }

            if (data_sector_number < 1 || data_sector_number >= NUM_SECTORS)
                return -2; 

            int next_sector_number = sector[data_sector_number].data.frwdf; 

            if (next_sector_number < 0 || next_sector_number >= NUM_SECTORS){
                rollback_inserted_sectors(freed_count, freed_sectors);
                return -2; 
            }
            
            if (insert_free_sector(data_sector_number) != 0){
                rollback_inserted_sectors(freed_count, freed_sectors);
                return -2; 
            }


            freed_sectors[freed_count++] = data_sector_number; 
            data_sector_number = next_sector_number; 
        }
    }
    
    // case 2: for a directory 
    else {
        int dir_sector_number = sector[found_sector].directory.dir[found_dir_entry_index].link; 

        if (dir_sector_number < 1 || dir_sector_number >= NUM_SECTORS)
            return -2; 

        int scanned_directory_sectors = 0; 

        //check if its entries are empty 
        int scan_sector = dir_sector_number; 
        while (scan_sector != 0){

            //check the scaned sectors 
            if (scanned_directory_sectors++ >= NUM_SECTORS){
                return -2; 
            }

            if (scan_sector < 1 || scan_sector >= NUM_SECTORS)
                return -2; 

            //check its entries 
            for (int i = 0; i < 25; i++){
                // not empty = can't delete
                if (sector[scan_sector].directory.dir[i].type != 'F')
                    return -3;
            }

            int next_sector = sector[scan_sector].directory.frwd;
            if (next_sector < 0 || next_sector >= NUM_SECTORS)
                return -2; 
            scan_sector = next_sector;
        }
        
        //all the dir_entries are empty -> now delete (first free) then update
        while (dir_sector_number != 0){
            int next_sector = sector[dir_sector_number].directory.frwd; 

            if (insert_free_sector(dir_sector_number) != 0){
                rollback_inserted_sectors(freed_count, freed_sectors);
                return -2; 
            }

            freed_sectors[freed_count++] = dir_sector_number;
            dir_sector_number = next_sector; 
        }
    }

    //for both cases 
    //update the parent directory after freeing all the sectors that belong to the file 
    sector[found_sector].directory.dir[found_dir_entry_index].type = 'F';
    sector[found_sector].directory.dir[found_dir_entry_index].name[0] = '\0';
    sector[found_sector].directory.dir[found_dir_entry_index].link = 0; 
    sector[found_sector].directory.dir[found_dir_entry_index].size = 0; 

    sector[found_sector].directory.free++; 
    return 0;
}


/* 
Read from the File (Retrieve previously stored data)
- validate
    - the input parameters 
    - the open_file_state 
    - whether the sector is a valid data sector or not 
- get the total size of the current open file  (can start reading from the current position)
- validate the current position 
    - size_left_to_read = total size - current position 
- if bytes_to_read > size_left_to_read
    - only read up to size_left_to_read
- else 
    - only read up to bytes_to_read 
- calculate the data sector number we need to travel to and the starting position in that data sector


*/
int read_file(char *buffer, int bytes_to_read){

    if (buffer == NULL || bytes_to_read < 0)
        return -1; 
    if (!open_file_state.is_open ||
        (open_file_state.access_mode != MODE_INPUT &&
        open_file_state.access_mode != MODE_UPDATE)
    )
        return -1; 

    int dir_sector_number = open_file_state.directory_sector_number;
    int entry_index = open_file_state.directory_entry_index;

    if (dir_sector_number < 0 || dir_sector_number >= NUM_SECTORS ||
        entry_index < 0 || entry_index >= 25    
    )
        return -1; 
    if (sector[dir_sector_number].directory.dir[entry_index].type != 'U')
        return -1; 

    int first_data_sector_link_num = sector[dir_sector_number].directory.dir[entry_index].link;  
    if( first_data_sector_link_num < 0 || first_data_sector_link_num >= NUM_SECTORS)
        return -1; 

    // validate the current position 
    int file_size = sector[dir_sector_number].directory.dir[entry_index].size; 

    if (open_file_state.current_position < 0 ||
        open_file_state.current_position > file_size
    )
        return -1; 
    
    // read up to either bytes_to_read or size_left_to_read 
    int size_left_to_read = file_size - open_file_state.current_position; 
    if (bytes_to_read > size_left_to_read){
        bytes_to_read = size_left_to_read; 
    }

    // file says data exists but no data sector
    if (bytes_to_read > 0 && first_data_sector_link_num == 0)
        return -1;

    // calculate which data sector and what actual postion inside that sector to start reeading using the current_position 
    int num_sector_to_travel_to = open_file_state.current_position / 504; 
    int byte_offset = open_file_state.current_position % 504; //offset for the file 
    int buffer_offset = 0; //offset for the buffer 
    
    int data_sector_num = first_data_sector_link_num; 
    for (int i = 0; i < num_sector_to_travel_to; i++){
        int next_sector = sector[data_sector_num].data.frwdf; 

        // broken data sector chain (need to travel but no sector to travel to)
        if (next_sector <=0 || next_sector >= NUM_SECTORS)
            return -1;

        data_sector_num = next_sector; 
    }

    // start reading
    // read the first chunk
    int first_chunk_bytes_to_read = 504 - byte_offset; 
    if (first_chunk_bytes_to_read > bytes_to_read){
        first_chunk_bytes_to_read = bytes_to_read;
    }

    // memcpy(destination, source, number_of_bytes)
    memcpy(buffer, sector[data_sector_num].data.userdata + byte_offset, first_chunk_bytes_to_read);
    // update 
    bytes_to_read -= first_chunk_bytes_to_read; 
    buffer_offset += first_chunk_bytes_to_read; 
    byte_offset = 0; 

    // read the remaining chunks 
    while (bytes_to_read > 0 ){
        data_sector_num = sector[data_sector_num].data.frwdf; 

        if (data_sector_num <= 0 || data_sector_num >= NUM_SECTORS) 
            return -1;

        int cur_bytes_to_read = (bytes_to_read < 504) ? bytes_to_read : 504; 

        memcpy(buffer + buffer_offset, sector[data_sector_num].data.userdata, cur_bytes_to_read);

        // update 
        buffer_offset += cur_bytes_to_read;
        bytes_to_read -= cur_bytes_to_read; 
    }
    
    // update the file position after reading 
    open_file_state.current_position += buffer_offset; 

    return 0; 
}


/*
ROOT - go to the root 
*/
void go_to_root(void){
    current_directory = 0; 
}


/*
SEEK - changes the current open file 's position
- validate if the postion is < the file size 
*/
int seek_file(int position){
    // validate 
    if (!open_file_state.is_open)
        return -1; 

    int dir_sector_number = open_file_state.directory_sector_number;
    int entry_index = open_file_state.directory_entry_index; 

    if (dir_sector_number < 0 ||
        dir_sector_number >= NUM_SECTORS ||
        entry_index < 0 ||
        entry_index >= 25)
            return -1;

    int file_size = sector[dir_sector_number].directory.dir[entry_index].size; 

    if (position < 0 || position > file_size)
        return -1; 

    // update 
    open_file_state.current_position = position;

    return 0; 
}


/* 
DIR - list all the directory entries ('U' regular files and 'D' directories)
*/
int list_directory(void){
    int scan_directory = current_directory; 

    while (true){
        if (scan_directory < 0 || scan_directory >= NUM_SECTORS)
            return -1; 

        for (int i = 0; i < 25; i++){
            char type = sector[scan_directory].directory.dir[i].type; 

            // regular file
            if (type == 'U'){
                printf("U %s %d bytes\n",
                    sector[scan_directory].directory.dir[i].name,
                    sector[scan_directory].directory.dir[i].size
                );
            }
            else if (type == 'D'){
                printf("D %s\n",
                    sector[scan_directory].directory.dir[i].name);
            }
            else if (type != 'F'){ // if not F -- invalid entry type
                return -1; 
            }
        }

        int next_directory = sector[scan_directory].directory.frwd; 
        if (next_directory < -1 || next_directory >= NUM_SECTORS) // root's frwd = -1
            return -1; 

        // no next directory 
        if (next_directory == 0 || next_directory == -1)   
            break;

        scan_directory = next_directory; 
    }
    return 0; 
}


/*
 CD -- change directory
- validate the name 
- find the directory inside the current directory's dir[] and its extension sectors
    - same name 
    - must be 'D' type 
- if found, set the current_directory to this directory entry's link (actual directory sector number)

return -2 not found / corrupt chain  
        0 success
*/
int change_directory(const char *name){
    if (name == NULL ||
        name[0] == '\0' ||
        strlen(name) > 8)
        return -1; 

    int scan_directory = current_directory; 
    if (scan_directory < 0 || scan_directory >= NUM_SECTORS){
        return -1; 
    }

    int found_sector; 
    int found_dir_entry_index; 

    // find the directory / file with the same name
    int result = find_entry_with_name(name, &found_sector, &found_dir_entry_index);
    if( result != 0){
        return result; 
    }

    char type = sector[found_sector].directory.dir[found_dir_entry_index].type; 
    if (type != 'D'){
        return -2; 
    }

   int result_directory = sector[found_sector].directory.dir[found_dir_entry_index].link;

   if (result_directory < 1 || result_directory >= NUM_SECTORS)
        return -2; 

    current_directory = result_directory;

    return 0; 
}


// helper -- check if a directory entry name already exists in dir[25] of the current directory
// if the current directory extends, also check in that extended directory (logic: both belong to 1 directory)
static bool dir_name_already_exists(const char *name){

    bool extends;
    int cur_dir = current_directory; 

    do{
        // does duplicate name exist in the current directory (reject if same directory or same file name exists)
        for(int i = 0; i < 25; i++){
            if (sector[cur_dir].directory.dir[i].type != 'F' && (strcmp(sector[cur_dir].directory.dir[i].name, name) == 0)){
                return true; 
            }
        }

        //check if the current directory extends
        int next_dir = sector[cur_dir].directory.frwd; 
        if (next_dir == 0 || next_dir == -1){
            //no additonal sector extends the current directory
            extends = false; 
        }
        else if (next_dir > 0){
            //the directory continues in sector "next" (keep searching there for duplicate name as well)
            extends = true; 
            cur_dir = next_dir;
        }
    } while (extends);

   return false; 
}


// helper find a directory entry index (extend if needed)
/*
- case a: check if the cur directory has extended multiple sectors
    - if so, scan all the directories' dir[25] for a 'F' spot 

- case b: check if the cur directory has "free > 0" (unused entries in this sector number)
    - scan the entire dir[25] and look for type = "F"
        -dir_entry_index = ..
        - new_subdirectory_number = remove_free_sector (for a new subdirectory sector)
        - call init_directory(new_subdirectory_number) (check for erorrs)
        - update the parent directory
            - at sector[cur_directory].directory.dir[dir_entry_index]
                - type = 'D'
                - strcpy the name 
                - link = new_subdirectory_number
                - size = 0
            - update parent free block
                - sector[cur_directory].directory.free--; 
*/
static int find_or_extend_directory_entry(int *entry_sector, int *entry_index){
    //ptr validation
    if (entry_sector == NULL || entry_index == NULL){
        return -1; 
    }
    int cur_dir = current_directory;

    //for clean up
    int extension_sector_number = -1; 

    int subdir_entry_sector = -1; 
    int subdir_entry_index = -1; 

    // case a: if the current directory has extended multiple sectors,
    // traverse to the sectors (scan dir[25] and an 'F' dir[])
    while (true){
        // stops when we find a free entry 
        for(int i = 0; i < 25; i++){
            if(sector[cur_dir].directory.dir[i].type == 'F'){
                subdir_entry_sector = cur_dir; 
                subdir_entry_index = i; 
                break; 
            }
        }
        if (subdir_entry_index != -1){
            break; 
        }

        int next_dir = sector[cur_dir].directory.frwd; 

        // end of the current directory sector 
        if (next_dir == 0 || next_dir == -1){
            break; 
        }

        cur_dir = next_dir; 
    }

    // case b: current directory don't have any free directory entry (must extend the directory)
    if (subdir_entry_index == -1){
        extension_sector_number = remove_free_sector(); 

        // clean up if error 
        if (extension_sector_number == -1){ // if remove_free_sector() fails 
            return -1; 
        }
        if (init_directory(extension_sector_number) != 0){ // if init_directory fails
            insert_free_sector(extension_sector_number);
            return -1;
        }

        // link the extended sector directory to the current directory
        sector[cur_dir].directory.frwd = extension_sector_number; 
        sector[extension_sector_number].directory.back = cur_dir; 

        // update the cur_dir 
        cur_dir = extension_sector_number;

        //update if extends (this is where we will create a subdirectory)
        subdir_entry_sector = extension_sector_number;
        subdir_entry_index = 0; 
    }

    *entry_sector = subdir_entry_sector;
    *entry_index = subdir_entry_index;

    return 0; 
}


static int rollback_inserted_sectors(int freed_count, const int freed_sectors[]){
    for (int i = freed_count - 1; i >= 0; i--){
        int removed_sector = remove_free_sector();

        if (removed_sector != freed_sectors[i])
            return -2; //removed sector is not the recently inserted sector 
    }       

    return 0; 
}


/*
helper - given a name, find out if it is a directory or a file 
    - iterate the current directory's entries    
        - compare the name
        - return the sector number and dir_entry_index 

return -2 broken/corrupted sector link
        -1 does not exist or invalid ptrs
        0 success
*/
static int find_entry_with_name(const char *name, int *found_sector, int *found_dir_entry_index){

    // validate the ptrs before using them
    if (name == NULL ||
        found_sector == NULL ||
        found_dir_entry_index == NULL
    )
        return -1; 

    // file or directory
    int cur_dir = current_directory; 
    if (cur_dir < 0 || cur_dir >= NUM_SECTORS) {
        return -2;
    }
    bool found = false; 

    int scanned_directory_sectors = 0; 

    while(true){

        // avoid looping forever if frwd links form a cycle 
        if (scanned_directory_sectors++ >= NUM_SECTORS)
            return -2; 

        for (int i = 0; i < 25; i++){
            // found the name 
            if (sector[cur_dir].directory.dir[i].type != 'F' &&
                strcmp(sector[cur_dir].directory.dir[i].name, name) == 0){

                *found_sector = cur_dir; 
                *found_dir_entry_index = i; 
                found = true; 
                break;
            }
        }
        if (found){
            break; 
        }

        // update 
        int next_dir = sector[cur_dir].directory.frwd; 
        if (next_dir < -1 || next_dir >= NUM_SECTORS){
            return -2; 
        }

        //no next dir
        if (next_dir == 0 || next_dir == -1){
            break; 
        }
        cur_dir = next_dir; 
    }

    // does not exist 
    if (!found){
        return -1; 
    }

   return 0; 
}
