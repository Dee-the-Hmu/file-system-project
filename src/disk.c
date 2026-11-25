#include "disk.h"

#include <string.h> //for strcpy
#include <stdbool.h> //to return boolean
#include <stdio.h> //for printf 
#include <stdlib.h> // for malloc() and free()

/* old code (kept to observe the idea behind the first project version)
a block = a struct instance 

will hold 
- disk = an array of 100 Blocks (all Block init to empty data and empty next block)
- Bitmap = an array of int (all init to 0)
*/ 
static Block disk[NUM_BLOCKS]; // static = private to disk.c file
static int bitmap[NUM_BLOCKS];

union block sector[NUM_SECTORS];
struct nodeType *free_list_head = NULL;

static bool is_valid_block_index(int block_index); //DELETE

static bool is_valid_sector_index(int sector_number);
static void clean_up_linked_list(struct nodeType *node);
static int init_directory(int sector_number);

/* 
verify the system's 
int, directory entry, directory sector, filedata sector, union sizes 
with sizeof 
*/
void verify_sizes(void){
    printf("\nsize of int = %zu\n", sizeof(int));
    printf("size of directory sector = %zu\n", sizeof(sector[0].directory));
    printf("size of directory entry = %zu\n", sizeof(sector[0].directory.dir[0]));
    printf("size of file data sector  = %zu\n", sizeof(sector[0].data));
    printf("sizeof (union block) = %zu\n", sizeof(union block));
}


/*
build the Free-Sector Linked List (creates nodes and link them for sectors 1-99)
return 0 success
        -1 error 
 */
int buildList(void){
    struct nodeType *prev = NULL; 

    for(int i = 1; i < NUM_SECTORS; i++){
        struct nodeType *new_node = malloc(sizeof(struct nodeType));

        // if malloc error occurs, clean up the already established free-sector linked list
        // set free_list_head back to NULL 
        if (new_node == NULL){
            clean_up_linked_list(free_list_head); 
            free_list_head = NULL; 
            return -1; 
        }

        new_node->info = i; 
        new_node->link = NULL; //must set link to NULL to avoid containing unpredictable address 

        // start of the linked list 
        if (free_list_head == NULL){
            free_list_head = new_node;
        }
        else {
            prev->link = new_node; 
        }
        prev = new_node; 
    }
    return 0; // success
}


/* 
remove_free_sector() 
    Removes and returns one free sector.
    temp = hold the head
    assign the head to the cur_head->link (next)
    free the temp (because the node is allocated with malloc))
returns 
    -1 if no free sector 
    else, index of the free sector
*/
int remove_free_sector(void){
    if(free_list_head == NULL){
        return -1; 
    }

    struct nodeType *temp = free_list_head;
    int free_sector_index = temp->info; 
    
    free_list_head= free_list_head->link; 
    free(temp); 

    return free_sector_index; 
}


/*
insert a free sector()
    create a free sector nodeType with the sector_number
    insert at the beginning of the linked list
    assign node->link = free_list_head
    assign free_list_head = node 

returns 
    -1 if invalid sector_number or couldn't insert
   else 0 (success)
*/
int insert_free_sector(int sector_number){
    if ((sector_number > 99) || (sector_number < 1)){
        return -1; 
    }
    struct nodeType *new_node = malloc(sizeof(struct nodeType)); 

    // malloc error
    if (new_node == NULL){
        return -1; 
    }
    new_node->info = sector_number; 
    new_node->link = free_list_head;
    free_list_head = new_node; 

    return 0; 
}


/*
init
- root directory for index 0 
- build the free sector linked list for index 1-99
*/
int init_disk(void) {
    
    // init sector 0 as the root directory
    if (init_directory(0) != 0){
        return -1; 
    }
    sector[0].directory.frwd = -1; //project requires root's frwd to be -1

    if (buildList() != 0){
        return -1; 
    }

    return 0; 

    /* old code (kept to observe the idea behind the first project version)
    for (int i = 0; i < NUM_BLOCKS; i++){
        disk[i].data[0] = '\0'; //empty string
        disk[i].next = -1; // no next block  

        bitmap[i] = 0;  // free 
    }
    */ 
}


/*
allocate 1 block 
- search for Bitmap for an elem that is 0 (free block)
    Linear Search for now 
    possible improvement for Search algorithm 
- change it to 1 (allocated)
- return the index of that block
- if full, return -1
*/
int allocate_block(void){

    //Linear Search for the free block 
    for (int i = 0; i < NUM_BLOCKS; i++){
        if (bitmap[i] == 0){ //found the free block
            bitmap[i] = 1;
            return i; 
        }
    }
    return -1; //no free blocks
}


/*
free 1 block with index 
- check if the index is valid (if not valid -> return -1)
- if the block is already free, return -2 (already free)
- else, 
    free the block 
        bitmap[block_index] = 0 
        reset the block's data and next
    return 0 (success)
*/

int free_block(int block_index){
    if (!is_valid_block_index(block_index))
        return -1; 
    if(bitmap[block_index] == 0)
        return -2; //already free
    
    bitmap[block_index] = 0; 
    disk[block_index].data[0] = '\0';
    disk[block_index].next = -1; 

    return 0; 
}


/* setter and getter for block's data 
Write to a Block 
***ASSUME the data is already chunked to fit into block size***

- return -1 (not successful or invalid index)
- write with strcpy
- return 0 (success)
*/
int write_block(int block_index, const char *data){

    //invalid index or block is not allocated yet (free)
    if (!is_valid_block_index(block_index) || bitmap[block_index] == 0){
        return -1; 
    }
    strcpy(disk[block_index].data, data);
    return 0; 
}

/*
Read from a Block 
- return -1 (invalid index or the block is free)
- read with strcpy 
- return 0 (success). 
*/
int read_block(int block_index, char* buffer){

    //invalid index or block is free (no data in it)
    if (!is_valid_block_index(block_index) || bitmap[block_index] == 0){
        return -1; 
    }
    strcpy(buffer, disk[block_index].data); 
    return 0; 
}

//setter and getter for next 
/*
setter 
- reject if the current block index is not valid or current block is not allocated
- if next_block == -1 (end of the current file/blocks chain) return 0
- 
*/
int set_next_block(int block_index, int next_index){
    //invalid index or current block is not allocated yet (free)
    if(!is_valid_block_index(block_index) || bitmap[block_index] == 0)
        return -1; 

    //end of the file for the current file/data
    if (next_index == -1){ 
        disk[block_index].next = -1; 
        return 0; 
    }

    //else, next must exist anad be allocated
    //invalid next index or next block is not allocated yet (free)
    if(!is_valid_block_index(next_index) || bitmap[next_index] == 0)
        return -1;

    disk[block_index].next = next_index;
    return 0; 
}

/*
Get the Index of Next Block 
- return -2 for error 
- else return the index of next block (can be -1 = end of the file)
*/
int get_next_block(int block_index){
    //invalid index or current block is not allocated yet (free)
    if(!is_valid_block_index(block_index) || bitmap[block_index] == 0)
        return -2; 
        
    return disk[block_index].next;
}

/*
filesystem when trying to write will check if there are ENOUGH free blocks
*/
int get_free_block_count(void){
    int blocks = 0; 
    for (int i = 0; i < NUM_BLOCKS; i++){
        if (bitmap[i] == 0){
            blocks++;
        }
    }
    return blocks;
}


/* 
helper - check if the block index is valid
*/
static bool is_valid_block_index(int block_index) {
    if (block_index < 0 || block_index >= NUM_BLOCKS){
        return false; 
    }
    return true; 
}

static bool is_valid_sector_index(int sector_number) {
    if (sector_number < 1 || sector_number > NUM_SECTORS - 1){
        return false; 
    }
    return true; 
}

//helper - clean up the linked list if an error happens
static void clean_up_linked_list(struct nodeType *cur_node){
    
    while (cur_node != NULL){
        struct nodeType *temp = cur_node->link; 
        free(cur_node);
        cur_node = temp; 
    }
}

// helper - initialize directory 
static int init_directory(int sector_number){
    if (!is_valid_sector_index(sector_number)){
        return -1; 
    }

    sector[sector_number].directory.back = -1; 
    sector[sector_number].directory.frwd = 0; //as in the project requirement, 0 means the end of a directory chain 
    sector[sector_number].directory.free = 25; 

    for(int i = 0; i < 25; i++){
        sector[sector_number].directory.dir[i].type = 'F'; //unused
        sector[sector_number].directory.dir[i].name[0] = '\0';
        sector[sector_number].directory.dir[i].link = 0; 
        sector[sector_number].directory.dir[i].size = 0; 
    }

    return 0; 
}
