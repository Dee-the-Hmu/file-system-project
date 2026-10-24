/*
handles CRUD 
*/

#include "filesystem.h"
#include "disk.h"
#include <stdbool.h>
#include <string.h> //for strcpy 

static FileMetadata files[MAX_FILES]; //array of file metadata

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

