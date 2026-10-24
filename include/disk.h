/*
responsible for 
Disk Allocation 
Free-Space Management on Bitmap
*/
#ifndef DISK_H
#define DISJ_H

#define NUM_BLOCKS 100
#define BLOCK_SIZE 64 //64 bytes per block

typedef struct {
    char data[BLOCK_SIZE];
    int next; 
} Block;

void init_disk(void); 
int allocate_block(void); 
void free_block(int block_index); 

#endif