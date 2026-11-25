/*
handles CRUD 
*/

#include "filesystem.h"
#include <stdbool.h>
#include <string.h> //for strcpy 
#include <stdio.h> 

// maintain the information for a Single OPEN file
struct open_file_state {
    bool is_open;
    int directory_sector_number;
    int directory_entry_index;
    enum access_mode access_mode;
    int current_position;
};


static bool dir_name_already_exists(const char *name); 

static int current_directory = 0; // set to the root

//creates one open-file state variable and initializes every field
static struct open_file_state open_file_state = {
    .is_open = false,
    .directory_sector_number = -1,
    .directory_entry_index = -1,
    .access_mode = '\0',
    .current_position = 0
};


/*
init
- call init disk (which init the root directory, builds the free-sector linked list)
- set current_directory
*/
void init_filesystem(void){
    init_disk(); 
    current_directory = 0; 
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

    return 0;
}


/*
Delete the file with its filename
o	
- return -1 file not exist
- return -2 error deleting (corrupted/invalid block chain)
- return 0 success 
*/
int delete_file(const char *filename) {
   
    return 0;
}


/* assume file is already created before writing
*** C string = has '\0' at the end each bl
Write to the File (Write data into allocated disk blocks.)
o	Calculate needed blocks
o	Find free blocks using the bitmap
o	Allocate those free blocks and write the data to each block
        #to remember, BLOCK_SIZE = 64 bytes 
        - first create a chunk of data (63 bytes in size)
            create a buffer_chunk[BLOCK_SIZE]
            use strcpy(buffer_chunk, data + offset, bytes to copy)
-   update the file metadata
-   return
        -2 (not enough free blocks)
        -3 (file doesn't exist)
        0 success

*/
int write_file(const char *filename, const char *data) {

     //to update the file meta data
    int file_index = find_file_index(filename);

    //file not exist 
    if (file_index == -1){
        return -3;
    }

    //see if the file will fit 
    //if there is content in the file (these blocks will be freed) count them as free 
    int num_blocks_will_be_freed = num_allocated_blocks(filename);
    if(num_blocks_will_be_freed < 0){
        return -2; //file does not exist or invalid index 
    }

    // Calculate needed blocks 
    int data_per_block = BLOCK_SIZE - 1; //the terminating '\0' at the end of each chunk

    int file_size = strlen(data); //get the file size - assuming only text file
    int needed_blocks = (file_size + data_per_block - 1) / data_per_block;  //ceiling division e.g. 100 bytes / 63 bytes = 1 (we need 2)

    //make sure enough blocks are available 
    int num_free_blocks = get_free_block_count();
    if (needed_blocks > num_free_blocks + num_blocks_will_be_freed){ //else return -2 
        return -2; 
    }

    //if updating the file with new content (older file blocks exist --> free them)
    if (files[file_index].first_block_index != -1) {
        if(free_file_blocks(files[file_index].first_block_index) != 0){
            return -2; 
        }
    }

    //update the metadata (old file's data are gone/freed)
    files[file_index].first_block_index = -1; 
    files[file_index].file_size = 0; 

    //allocate block and write at the block 
    //get hold of the first block index to set the file's metadata first_index_block
    //get hold of the previous block index to connect with the block's next 
    int first_block_index = -1; 
    int previous_block_index = -1; 

    int offset = 0; 
    while (offset < file_size){ //will copy block by block 

        //allocate a block --> fail if full 
        int allocated_block_index = allocate_block();
        if (allocated_block_index == -1){ //return -1 if full 

            //*** if can't allocate a block--> clean up or rollback */
            if(first_block_index != -1)
                free_file_blocks(first_block_index);
            return -2; //no free blocks
        }
        
        // get the size of the current block 
        int remaining_size = file_size - offset; 
        int current_chunk_size; 

        if (remaining_size < data_per_block){ //last block (partial block size)
            current_chunk_size = remaining_size; 
        }
        else { // 1 full block size
            current_chunk_size = data_per_block; 
        }

        // create a buffer for a chunk 
        char buffer_chunk[BLOCK_SIZE];

        //copy "currenet_chunk_size" bytes into buffer_chunk 
        strncpy(buffer_chunk, data + offset, current_chunk_size); //syntax = strncpy(destination, source, bytes to copy);

        //add the terminating '\0' at the end of each chunk
        buffer_chunk[current_chunk_size] = '\0';

        //if there is a previous block index, connect with it (set the previous block's next -> to current allocated block index )
        if (previous_block_index != -1){
           if (set_next_block(previous_block_index, allocated_block_index) != 0){
                
                //*** if can't set the chain--> clean up or rollback */
                free_block(allocated_block_index); //this newly allocated block is not linked yet
                if(first_block_index != -1)
                    free_file_blocks(first_block_index);
                return -2; //invalid index or block is not allocated yet
            }
        }
        //update the previous block index 
        previous_block_index = allocated_block_index; 

        //set the first_block index if not set it yet (this is the first block)
        if (first_block_index == -1){
            first_block_index = allocated_block_index;
        }

        //only write to the block (if no error occurs on the way)
        if (write_block(allocated_block_index, buffer_chunk) == -1){

            //*** if can't write --> clean up or rollback */
            free_file_blocks(first_block_index);
            return -2; //invalid index or block is not allocated yet
        }
        offset += current_chunk_size;
    }

    //update the metadata
    files[file_index].file_size = file_size;
    files[file_index].first_block_index = first_block_index;

    return 0;    
}


/* 
Read from the File (Retrieve previously stored data)
o	Find the file’s allocated blocks 
o	retrieve its data.
    return 
        -1 = file not exist 
        -2 = file reading error 
        0 successful
***! buffer passed by the caller must be large enough to hold the entire file
*/
int read_file(const char *filename, char *buffer){
    int file_index = find_file_index(filename);
    int first_block_index;

    //file not exist 
    if (file_index == -1){
        return -1;
    }

    first_block_index = files[file_index].first_block_index;

    //find all the blocks and READ them 
    int curr_block_index = first_block_index; 
    int next_block_index; 

    //init the output buffer
    buffer[0] = '\0'; //since strcat searches for the existing '\0' before appending

    //use another buffer to read each block 
    char block_buffer[BLOCK_SIZE];

    while(curr_block_index != -1){        
        int read_block_return = read_block(curr_block_index, block_buffer); //success 0, invalid index or block is free (no data in it) -1

        if(read_block_return != 0){
            return -2; //invalid index OR a free/empty block
        }

        //append the current block buffer  to the output buffer
        strcat(buffer, block_buffer); 

        //get next block
        next_block_index = get_next_block(curr_block_index); //success "next block index", end of chain -1, invalid index or the cur block index is not allocated yet -2
        if(next_block_index == -2) { //invalid index or current block is not allocated yet (free)
            return -2;
        }
        curr_block_index = next_block_index;
    }
    return 0; 
}


/*
List Files
o	Iterate the metadata array
        - print “Name” “Size” “Allocated Blocks” 
*/
void list_files(void){

    //syntax = % [flags] [width] type
    printf("%-32s %-10s %-10s\n", "Filename", "Size (bytes)", "Blocks"); //syntax %s = string, %d = integer,  - = left align, reverse 32 char spacs 
    printf("--------------------------------------------------------\n");
    for(int i = 0; i < MAX_FILES; i++){
        if (files[i].in_use == true){
            
            printf("%-32s %-10d %-10d\n",
                files[i].name,
                files[i].file_size,
                num_allocated_blocks(files[i].name));
        }
    }
}

int get_file_size(const char *filename){
    int file_index = find_file_index(filename);

    if (file_index == -1){
        return -1; //file does NOT exist
    }

    return files[file_index].file_size; 
}


//helper 
/*
return the file index in the FileMetadata Files array
return -1 if not found 
*/
static int find_file_index(const char *filename){
    for (int i = 0; i < MAX_FILES; i++){
        if(files[i].in_use && strcmp(files[i].name, filename) == 0){
            return i;
        }
    }
    return -1;
}

/*
find all the blocks of a file and free them 
mark those block indices free in Bitmap
return
    -2 invalid index or already free block
    0 success
*/
static int free_file_blocks(int first_block_index){
    int curr_block_index = first_block_index; 
    int next_block_index; 
    while(curr_block_index != -1){
        next_block_index = get_next_block(curr_block_index); //success "next block index", end of chain -1, invalid index or the cur block index is not allocated yet -2

        if(next_block_index == -2) { //invalid index or current block is not allocated yet (free)
            return -2;
        }
        
        int free_block_return = free_block(curr_block_index); //success 0, already free -2, invalid the pass in curr_block_index -1

        if(free_block_return != 0){
            return -2; //invalid index OR already free block
        }
        curr_block_index = next_block_index;
    }
    return 0; 
}

/*
find the number of allocated blocks for a file
return 
    -1 file does not exist
    -2 invalid index or current block is not allocated (invalid block chain)
    else return the total 
*/
static int num_allocated_blocks(const char *filename){
    int file_index = find_file_index(filename); 

    if(file_index == -1){
        return -1; //does not exist 
    }

    int first_block_index = files[file_index].first_block_index; 

    if (first_block_index == -1){ //no blocks allocated for this file 
        return 0; 
    }

    int total = 0; 
    int curr_block_index = first_block_index; 
    int next_block_index; 
    while(curr_block_index != -1){
        total++; 
        
        next_block_index = get_next_block(curr_block_index); 
        if(next_block_index == -2){ //invalid index or current block is not allocated yet (free)
            return -2; 
        }
        curr_block_index = next_block_index; 
    }
    return total; 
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