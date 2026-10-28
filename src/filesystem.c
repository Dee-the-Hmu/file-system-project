/*
handles CRUD 
*/

#include "filesystem.h"
#include "disk.h"
#include <stdbool.h>
#include <string.h> //for strcpy 

static FileMetadata files[MAX_FILES]; //array of file metadata
static int find_file_index(const char *filename);


/*
init
- an array of FileMetadata
- each elem initialized
*/
void init_filesystem(void){
    for (int i = 0; i < MAX_FILES; i++) {
        files[i].name[0] = '\0';
        files[i].file_size = 0; 
        files[i].first_block_index = -1; 
        files[i].in_use = false;
    }
}


/*
Create File 
- **Filenames must be UNIQUE (check with 1 loop whether the same filename exist)
- Linear search for an available (in_use is false) place in the FileMetadata Array 
    - create the metadata
    - set its filename / all other metadata fields
    - return 0 (success)
- return -1 (no available space)
- ADDON: can handle the differrent errors with different error codes
*/
int create_file(const char *filename){
    //filename too long (MAX_FILENAME = 32 which is at most 31 characters + '\0)
    if (strlen(filename) >= MAX_FILENAME){ 
        return -1; 
    }
    //search if filename already exist 
    for (int i = 0; i < MAX_FILES; i++){
        if (files[i].in_use && strcmp(files[i].name, filename) == 0) {
            return -1;
        }
    }
    //otherwise, create file (add its metadata at available space)
    for (int i = 0; i < MAX_FILES; i++) {
        if(!files[i].in_use) {
            strcpy(files[i].name, filename);
            files[i].file_size = 0; 
            files[i].first_block_index = -1; 
            files[i].in_use = true;
            return 0; 
        }
    }
    return -1; //no available space
}


/*
Delete the file with its filename
o	Find the file’s metadata 
o	Find all blocks allocated to that file (go from first block)
o	Mark those free in Bitmap 
o	Remove the file’s metadata -- just make in_use = false (can be overwritten in the future)

- return -1 file not exist
- return -2 error deleting (corrupted/invalid block chain)
- return 0 success 
*/
int delete_file(const char *filename) {
    //find the filemetadata
    int file_index = find_file_index(filename);
    int first_block_index;

    //file not exist 
    if (file_index == -1){
        return -1;
    }

    first_block_index = files[file_index].first_block_index;

    //free all the blocks and mark them free in Bitmap
    if (free_file_blocks(first_block_index) != 0){
        return -2;
    }

    //Remove the file's metadata 
    files[file_index].in_use = false; 
    files[file_index].name[0] = '\0';
    files[file_index].file_size = 0; 
    files[file_index].first_block_index = -1;
    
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
*/
int write_file(const char *filename, const char *data) {

     //to update the file meta data
    int file_index = find_file_index(filename);

    //file not exist 
    if (file_index == -1){
        return -3;
    }

    //Calculate needed blocks 
    int file_size = strlen(data); //get the file size - assuming only text file
    int needed_blocks = file_size / (BLOCK_SIZE - 1); 

    //make sure enough blocks are available 
    int num_free_blocks = get_free_block_count();
    if (num_free_blocks < needed_blocks){ //else return -2 
        return -2; 
    }

    //allocate block and write at the block 
    //get hold of the first block index to set the file's metadata first_index_block
    //get hold of the previous block index to connect with the block's next 
    int first_block_index = -1; 
    int previous_block_index = -1; 

    int offset = 0; 
    while (offset +  (BLOCK_SIZE - 1) <=  file_size){ //not including the last chunk
        char buffer_chunk[BLOCK_SIZE]; 

        //copy 63 bytes into buffer_chunk 
        strncpy(buffer_chunk, data + offset, BLOCK_SIZE - 1); //syntax = strncpy(destination, source, bytes to copy);

        //add the terminating '\0' at the end of each chunk
        buffer_chunk[BLOCK_SIZE - 1] = '\0';

        int allocated_block_index = allocate_block();
        if (allocated_block_index == -1){ //return -1 if full 
            return -2; //no free blocks
        }

        //if there is a previous block index, connect with it (set its next -> to current allocated block index )
        if (previous_block_index != -1){
           if (set_next_block(previous_block_index, allocated_block_index) != 0){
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
            return -1; //invalid index or block is not allocated yet
        }

        offset += (BLOCK_SIZE - 1);
    }

    //for the final chunk/block (the last chunk may NOT fill an entire block) --> only copy the exact size 
    int remaining = file_size - offset; 
    if (remaining > 0){
        char buffer_chunk[BLOCK_SIZE]; 

        strncpy(buffer_chunk, data + offset, remaining); //copy exactly that size of remaining
        buffer_chunk[remaining] = '\0';

        int allocated_block_index = allocate_block();
        if (allocated_block_index == -1){ //return -1 if full 
            return -2; //no free blocks
        }

        //if there is a previous block index, connect with it (set its next -> to current allocated block index )
        if (previous_block_index != -1){
           if (set_next_block(previous_block_index, allocated_block_index) != 0){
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
            return -1; //invalid index or block is not allocated yet
        }
    }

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