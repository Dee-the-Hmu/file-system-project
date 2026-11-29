#include "disk.h"

#include <string.h> //for memcpy
#include <stdbool.h> //to return boolean
#include <stdio.h> //for printf 
#include <stdlib.h> // for malloc() and free()

/*
a sector = a struct instance (either a subdirectory or data)

will hold 
- union block sector = an array of 100 sectors (0 = root directory)
- nodeType *free_list_heaad = a ptr to the head of the free-sector linked list
*/ 
union block sector[NUM_SECTORS];
struct nodeType *free_list_head = NULL;

static bool is_valid_sector_index(int sector_number);
static void clean_up_linked_list(struct nodeType *node);
static bool sector_already_in_free_list(int sector_number);


/* 
verify the system's 
int, directory entry, directory sector, filedata sector, union sizes 
with sizeof 
*/
int verify_sizes(void){
    size_t int_size = sizeof(int);
    size_t directory_size = sizeof(sector[0].directory);
    size_t entry_size = sizeof(sector[0].directory.dir[0]);
    size_t data_size = sizeof(sector[0].data);
    size_t union_size = sizeof(union block);

    printf("size of int = %zu\n", int_size);
    printf("size of directory sector = %zu\n", directory_size);
    printf("size of directory entry = %zu\n", entry_size);
    printf("size of file-data sector = %zu\n", data_size);
    printf("size of union block = %zu\n", union_size);

    if (int_size != 4 ||
        directory_size != 512 ||
        entry_size != 20 ||
        data_size != 512 ||
        union_size != 512) {
        return -1;
    }
    return 0;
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
    if ((sector_number < 1) || (sector_number > NUM_SECTORS - 1))
        return -1; 
    if (sector_already_in_free_list(sector_number))
        return -1; 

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
    sector[0].directory.frwd = -1; //project requires root's frwd to be -1 where other subdirectories's frwd starts with 0

    if (buildList() != 0){
        return -1; 
    }

    return 0; 
}


/* initialize directory 
init its back, frwd, free
init its 25 directory entries dir[25]
*/
int init_directory(int sector_number){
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


/* 
init data_sector 
*** assume sector_number is allocated from free_list and is checked for error ***
*/
int init_data_sector(int sector_number, int previous_sector_number){
    // also make sure sector_number 
    if(sector_number < 1 || !is_valid_sector_index(sector_number) || previous_sector_number < 0 || (!is_valid_sector_index(previous_sector_number))){
        return -1; 
    }
    sector[sector_number].data.backf = previous_sector_number; 
    sector[sector_number].data.frwdf = 0; 
    memset(sector[sector_number].data.userdata, 0, 504); //memset(destination, value, number_of_bytes) set 504 bytes of userdata to 0 
    
    return 0; 
}

/* 
Write to a sector[sector_number].data.userdata
***ASSUME the data is already chunked to fit into block size***

- return -1 (invalid sector number || bytes size > allowed 504)
- write with memcpy
- return 0 (success)
*/
int write_userdata_to_sector(int sector_number, const char *data, int bytes_to_copy){
    if (!is_valid_sector_index(sector_number) || bytes_to_copy > 504 ||
        bytes_to_copy < 0 ||
        data == NULL){
        return -1; 
    }

    memcpy(sector[sector_number].data.userdata, data, bytes_to_copy); //syntax = memcpy(destination, source, number_of_bytes)
    return 0; 
}


/*
Read from a sector 
*** with memcpy() --> buffer must be allocated (CANNOT BE NULL) in the func that call this ***
*** caller must ensure that the sector_number is that of a file-data sector (not that of a directory) ***

- return -1 (invalid)
- read with memcpy
- return 0 (success). 
*/
int read_userdata_from_sector(int sector_number, char* buffer, int bytes_to_copy){

    if (!is_valid_sector_index(sector_number) || bytes_to_copy > 504 ||
        bytes_to_copy < 0 ||
        buffer == NULL){
        return -1; 
    }

    memcpy(buffer, sector[sector_number].data.userdata, bytes_to_copy); 
    return 0; 
}

/*
when the user exits the program
- free all the free_list nodes 
- start from the head
- call the helper  --  clean_up_linked_list(node)

*/
void cleanup_disk(void) {
    clean_up_linked_list(free_list_head); 
    free_list_head = NULL;
}


/* 
helper - check if the sector index / sector_number is valid
*/
static bool is_valid_sector_index(int sector_number) {
    if (sector_number < 0 || sector_number > NUM_SECTORS - 1){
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


// helper - loop thru the linked list and see if the sector_number is already in the free_list
static bool sector_already_in_free_list(int sector_number){
    if (free_list_head == NULL){
        return false;
    }

    struct nodeType *cur = free_list_head;
    while(cur != NULL){
        if (cur->info == sector_number){
            return true;
        }
        cur = cur->link;
    }
    return false;
}
