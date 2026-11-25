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
#include "disk.h"

#define MAX_FILENAME 32 //31 characters with terminator '\0'
#define MAX_FILES 100 //for metadata array 
#define MAX_FILE_SIZE (NUM_BLOCKS * (BLOCK_SIZE - 1))



typedef struct {
    char name[MAX_FILENAME]; 
    int file_size; 
    int first_block_index; 
    bool in_use; 
} FileMetadata;


void init_filesystem(void);

int create_directory(const char *name); 

int create_file(const char *filename);
int delete_file(const char *filename);

int write_file(const char *filename, const char *data);
int read_file(const char *filename, char *buffer); 

void list_files(void);

int get_file_size(const char *filename); 

#endif

