#include "filesystem.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NAME_LIMIT 8

enum command_type {
    CMD_INVALID, 
    CMD_CREATE, 
    CMD_DELETE, 
    CMD_OPEN,
    CMD_CLOSE,
    CMD_READ,
    CMD_WRITE,
    CMD_SEEK,
    CMD_DIR,
    CMD_CD,
    CMD_ROOT,
    CMD_EXIT
};

static void display_menu(void);
static enum command_type get_user_cmd(const char *input);


static void handle_create_file(void);
static void handle_write_file(void);
static void handle_read_file(void);
static void handle_delete_file(void);

int main(void)
{
    verify_sizes();
    
    init_filesystem();

    while (true) {
        display_menu();

        // get user's input
        char input[1024]; 
        printf("> ");
    
        // Reads one entire line, including spaces, from (stdin: keyboard input)
        if (fgets(input, sizeof(input), stdin) == NULL){
            break; 
        }

        // replaces the newline added by user's Enter with '\0'
        input[strcspn(input, "\n")] = '\0'; // strcspn(input, "\n") = returns the index of the 1st \n


        switch (get_user_cmd(input)) {
            case CMD_INVALID:
                printf("Invalid command\n");
                break;

            case CMD_CREATE:
                // parse CREATE arguments
                break;

            case CMD_DELETE:
                // parse name, then call delete_file()
                break;

            case CMD_OPEN:
                // parse mode and name, then call open_file()
                break;

            case CMD_CLOSE:
                close_file();
                break;

            case CMD_READ:
                // parse byte count, then call read_file()
                break;

            case CMD_WRITE:
                // parse byte count and data, then call write_file()
                break;

            case CMD_SEEK:
                // parse position, then call seek_file()
                break;

            case CMD_DIR:
                list_directory();
                break;

            case CMD_CD:
                // parse name, then call change_directory()
                break;

            case CMD_ROOT:
                go_to_root();
                break;

            case CMD_EXIT:
                printf("Exiting...\n");
                return 0;
        }
    }
}

static void display_menu(void) {
    printf("\n========================================\n");
    printf("          MINI FILE SYSTEM\n");
    printf("========================================\n");
    printf("CREATE U name       Create a regular file\n");
    printf("CREATE D name       Create a directory\n");
    printf("DELETE name         Delete a file or empty directory\n");
    printf("OPEN I name         Open for reading\n");
    printf("OPEN O name         Open for writing\n");
    printf("OPEN U name         Open for reading and writing\n");
    printf("CLOSE               Close the open file\n");
    printf("READ number         Read requested bytes\n");
    printf("WRITE number data   Write data to the open file\n");
    printf("SEEK position       Move the file position\n");
    printf("DIR                 List current directory\n");
    printf("CD name             Change directory\n");
    printf("ROOT                Go to root directory\n");
    printf("EXIT                Exit the program\n");
    printf("----------------------------------------\n");
    printf("Enter command: ");
}

/*
maps user command with the enum
    - extracts the first word
    - compares with the allowed commands - 
        CREATE, DELETE, OPEN, CLOSE, READ, WRITE, SEEK, DIR, CD, ROOT, EXIT
*/
static enum command_type get_user_cmd(const char *input){
    char command[16];

    // extract the first word and store it in command
    // "%15s" = read the first word until a whitespace (up to 15 chars)
    ssanf(input, "%15s", command); // syntax sscanf(input, "%15s", command) 

    if (strcmp(command, "CREATE") == 0)
        return CMD_CREATE; 
    else if (strcmp(command, "DELETE" ) == 0)
        return CMD_DELETE; 
    else if (strcmp(command, "OPEN") == 0)
        return CMD_OPEN; 
    else if (strcmp(command, "CLOSE") == 0)
        return CMD_CLOSE; 
    else if (strcmp(command, "READ" ) == 0)
        return CMD_READ;
    else if (strcmp(command, "WRITE" ) == 0)
        return CMD_WRITE; 
    else if (strcmp(command, "SEEK") == 0)
        return CMD_SEEK;
    else if (strcmp(command, "DIR") == 0)
        return CMD_DIR;
    else if (strcmp(command, "CD") == 0)
        return CMD_CD;
    else if (strcmp(command, "ROOT") == 0)
        return CMD_ROOT;
    else if (strcmp(command, "EXIT") == 0)
        return CMD_EXIT;
    else
        return CMD_INVALID;
}


/*
handle creating a file
- get the filename
- try to create the file
- handle the different create_file error codes
*/
static void handle_create_file(void){
}

/* 
handle writing to a file
- get filename
- create a buffer large enough to store the user's input using the max file size
- get the user input
- store it in a buffer
    fgets() = read 1 line...syntax = fgets(destination, max_size, input_source)
    fgets() **** preserves \n
- call write_file
*/
static void handle_write_file(void){

}

/* 
handle_read_file
- get filename
- get filesize 
- create a buffer large enough 
- read file
- print the buffer
 */
static void handle_read_file(void){

}

/*
handle delete file
- get file name 
- delete the file
*/
static void handle_delete_file(void){

}


/* 
parsers 
    - parse_create_command()
        - extract the command, type, and name (must be only 3 fields)
        - validate each 
    - parse_delete_command() 
    - parse_open_command()
    - parse_read_command()
    - parse_write_command()
    - parse_seek_command()
    - parse_cd_command()
*/

// CREATE U name or CREATE D name 
static int parse_create_command(const char *input, char *create_type, char *name){
    char command[16];
    char extra; //will reject if more than 3 fields 

    if (input == NULL || create_type == NULL || name == NULL)
        return -1; 

    int fields = sscanf(input, "%15s %c %8s %c", command, create_type, name, &extra); 

    // only accept CREATE U name and CREATE D name 
    if (fields != 3 || strcmp(command, "CREATE") != 0)
        return -1; 

    if (*create_type != 'U' && create_file!= 'U')
        return -1; 

    return 0; 
}

// DELETE name
static int parse_delete_command(const char *input, char *name){
    char command[16]; 
    char extra; 

    if (input == NULL || name == NULL)
        return -1; 

    int fields = sscanf(input, "%15s %8s %c", command, name, &extra); 

    if (fields != 2 || strcmp(command, "DELETE") != 0) 
        return -1;

    return 0; 
}

// OPEN I name or OPEN O name or OPEN U name 
static int parse_open_command(const char *input, enum access_mode *mode, char *name){
    char command[16];
    char mode_char; 
    char extra; 

    if (input == NULL || mode == NULL || name == NULL)
        return -1; 

    int fields = sscanf(input, "%15s %c %8s %c", command, &mode_char, name, &extra);

    if (fields != 3 || strcmp(command, "OPEN") != 0)
        return -1; 
    
    if (mode_char == 'I')
        *mode = MODE_INPUT;
    else if (mode_char == 'O')
        *mode = MODE_OUTPUT;
    else if (mode_char == 'U')
        *mode = MODE_UPDATE;
    else    
        return -1; 

    return 0;
}

// READ number 
static int parse_read_command(const char *input, int *bytes_to_read){
    char command[16];
    char extra;

    if (input == NULL || bytes_to_read == NULL)
        return -1;

    int fields = sscanf(input, "%15s %d %c", command, bytes_to_read, &extra);

    if (fields != 2 || strcmp(command, "READ") != 0 || *bytes_to_read < 0)
        return -1;

    return 0;
}

// WRITE number data 
//** means data = ptr to a ptr
// *data = ptr to a string
// **data = 1 char from the string
static int parse_write_command(const char *input, int *bytes_to_write, const char **data){ 
    char command[16];
    int data_start;

    if (input == NULL || bytes_to_write == NULL || data == NULL) {
        return -1;
    }

    // data start stores the position in the input after the byte counts
    // e.g. WRITE 6 WORLD 
    // data_start = 7 (index 7)
    int fields = sscanf(input, "%15s %d%n", command, bytes_to_write, &data_start);

    if (fields != 2 || strcmp(command, "WRITE") != 0 || *bytes_to_write < 0 || input[data_start] != ' ') 
        return -1;
    
    // Skip the separator after the byte count (Any additional spaces remain part of the data)
    // set the *data to point to the data portion of the input
    *data = input + data_start + 1;

    // if the data is less than the number of bytes to write -- reject
    if (strlen(*data) < (size_t)*bytes_to_write) {
        return -1;
    }

    return 0;
}

// SEEK number
static int parse_seek_command(const char *input, int *position)
{
    char command[16];
    char extra;

    if (input == NULL || position == NULL)
        return -1;

    int fields = sscanf(input, "%15s %d %c", command, position, &extra);

    if (fields != 2 || strcmp(command, "SEEK") != 0 || *position < 0) 
        return -1;
    
    return 0;
}

// CD name 
static int parse_cd_command(const char *input, char *name)
{
    char command[16];
    char extra;

    if (input == NULL || name == NULL)
        return -1;

    int fields = sscanf(input, "%15s %8s %c", command, name, &extra);

    if (fields != 2 || strcmp(command, "CD") != 0)
        return -1;

    return 0;
}
