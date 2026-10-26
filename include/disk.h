/*
responsible for 
Disk Allocation 
Free-Space Management on Bitmap
*/
#ifndef DISK_H
#define DISK_H

#include <stdbool.h>

#define NUM_BLOCKS 100
#define BLOCK_SIZE 64 //64 bytes per block

typedef struct {
    char data[BLOCK_SIZE];
    int next; 
} Block;

void init_disk(void); 
int allocate_block(void); 
int free_block(int block_index); 

//getters and setters for Block's data and next 
int write_block(int block_index, const char *data);
int read_block(int block_index, char *buffer);

int set_next_block(int block_index, int next_index); 
int get_next_block(int block_index);

bool is_valid_block_index(int block_index);
int get_free_block_count(void);

#endif