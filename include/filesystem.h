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

enum access_mode {
    MODE_INPUT = 'I', //program read 
    MODE_OUTPUT = 'O', //program write 
    MODE_UPDATE = 'U', //program both read and write
};


void init_filesystem(void);

int create_directory(const char *name); 
int create_file(const char *name);

int open_file(const char *name, enum access_mode access_mode); 
int close_file(void);

int write_file(const char *data, int bytes_to_write);
int read_file(char *buffer, int bytes_to_read); 

int delete_entry(const char *filename); // for both file and directory

// commands
void go_to_root(void); // ROOT 
int seek_file(int position); // SEEK 
int list_directory(void); // DIR 
int change_directory(const char *name); // CD 


int get_file_size(const char *filename); 

#endif

