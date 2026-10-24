/*
responsible for 
Create / Delete file 
Write / Read file 
List File 

will keep an array of file-metadata
*/

#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdbool.h>

#define MAX_FILENAME 32 //31 characters with terminator '\0'
#define MAX_FILES 100 //for metadata array 

typedef struct {
    char name[MAX_FILENAME]; 
    int size; 
    int first_block_index; 
    bool in_use; 
} FileMetadata;

static FileMetadata files[MAX_FILES]; //array of file metadata


#endif