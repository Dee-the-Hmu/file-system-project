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

//prof provided structs
union block { 
	struct { 
		int back; 
		int frwd; 
		int free; //unused entries in this sector
		
		struct { 
			char type; 
			char name[9]; 
			int link;
			short size; 
		} dir[25]; //array of 25 directory entries 
	} directory;
	
	 struct { 
		int backf; 
		int frwdf; 
		char userdata[504]; 
	} data; 
};

extern union block sector[100]; //extern means sector exists somewhere else (each .c file uses the same sector array)

void init_disk(void); 
int allocate_block(void); 
int free_block(int block_index); 

//getters and setters for Block's data and next 
int write_block(int block_index, const char *data);
int read_block(int block_index, char *buffer);

int set_next_block(int block_index, int next_index); 
int get_next_block(int block_index);

int get_free_block_count(void);

#endif
