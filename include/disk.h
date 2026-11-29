/*
responsible for 
Disk Allocation 
Free-Space Management on Bitmap
*/
#ifndef DISK_H
#define DISK_H

//use prof suggested names
#define NUM_SECTORS 100 //100 sectors, numbered 0–99.
#define SECTOR_SIZE 512 //Each sector is exactly 512 bytes.


//prof provided structs
union block { 
	struct { 
		int back; 
		int frwd; 
		int free; //unused entries in this sector
		
		struct { 
			char type; 
			char name[9]; 
			int link; // Each file’s directory entry stores the first data sector.
			short size; 
		} dir[25]; //array of 25 directory entries 
	} directory;
	
	 struct { 
		int backf; 
		int frwdf; 
		char userdata[504]; // stores 504 bytes of actual file content
	} data; 
};

//for the free-sector linkedlist 
struct nodeType {
    int info; //index of the node 
    struct nodeType *link; //ptr to the next node
};

extern struct nodeType *free_list_head; // for a linked list of "free" sectors 

extern union block sector[100]; //extern means sector exists somewhere else (each .c file uses the same sector array)

//verify the system's int, directory entry, directory sector,  filedat sector, union sizes with sizeof as Prof stated
int verify_sizes(void);

// required operations buildList, Remove, Insert 
int buildList(void);
int remove_free_sector(void);
int insert_free_sector(int sector_number);

// init the root directory and call buildList()
int init_disk(void); 
int init_directory(int sector_number);
int init_data_sector(int sector_number, int previous_sector_number);

//getters and setters for sector's data 
int write_userdata_to_sector(int block_index, const char *data, int bytes_to_copy);
int read_userdata_from_sector(int block_index, char *buffer, int bytes_to_copy);

// clean up the free_list (free)
void cleanup_disk(void);


#endif
