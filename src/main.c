#include "filesystem.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <limits.h> //for SHRT_MAX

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

static int parse_create_command(const char *input, char *create_type, char *name);
static int parse_delete_command(const char *input, char *name);
static int parse_open_command(const char *input, enum access_mode *mode, char *name);
static int parse_read_command(const char *input, int *bytes_to_read);
static int parse_write_command(const char *input, int *bytes_to_write, const char **data);
static int parse_seek_command(const char *input, int *position);
static int parse_cd_command(const char *input, char *name);


static void handle_create_file(void);
static void handle_write_file(void);
static void handle_read_file(void);
static void handle_delete_file(void);

int main(void)
{
    if (verify_sizes() != 0){
        printf("Incorrect structure sizes.\n");
        printf("Exiting...\n");
        return -1; 
    }
    init_filesystem();

    while (true) {
        display_menu();

        // get user's input (allows up to max short file size + command text)
        char input[SHRT_MAX + 32]; 
        printf("> ");
    
        // fgets() = Reads one entire line, including spaces, from (stdin: keyboard input)
        // fgets() return a ptr to input or NULL if it reaches EOF or input error
        if (fgets(input, sizeof(input), stdin) == NULL){
            cleanup_disk(); 
            return 0; 
        }

        // replaces the newline added by user's Enter with '\0'
        input[strcspn(input, "\n")] = '\0'; // strcspn(input, "\n") = returns the index of the 1st \n


        switch (get_user_cmd(input)) {
            case CMD_INVALID:
                printf("Invalid command\n");
                break;

            case CMD_CREATE: {
                // parse and create
                char create_type;
                char name[9];
                if (parse_create_command(input, &create_type, name) != 0){
                    printf("Invalid CREATE command\n");
                    break;
                }

                int result; 
                   
                if (create_type == 'U')
                    result = create_file(name);    
                else 
                    result = create_directory(name);

                if (result == 0)
                    printf("Created successfully\n");
                else 
                    printf("CREATE failed\n");
                break;
            }

            case CMD_DELETE: {
                // parse name, then call delete_file()
                char name[9];

                if (parse_delete_command(input, name) != 0){
                    printf("Invalid DELETE command\n");
                    break; 
                }
                int result = delete_entry(name); 

                if (result == 0)
                    printf("Deleted successfully\n");
                else if (result == -2)
                    printf("Deletion error: corrupted chain\n");
                else if (result == -3)
                    printf("Directory is not empty\n");
                else 
                    printf("Cannot delete\n"); 
                break;
            }

            case CMD_OPEN: {
                // parse mode and name, then call open_file()
                enum access_mode mode; 
                char name[9];
                if (parse_open_command(input, &mode, name) != 0){
                    printf("Invalid OPEN command\n");
                    break; 
                }
                int result = open_file(name, mode);
                    
                if (result == 0)
                    printf("File opened successfully\n");
                else 
                    printf("Cannot open file\n");
                break;
            }

            case CMD_CLOSE: {
                int result = close_file(); 
                if (result == 0)
                    printf("File closed successfully\n");
                else
                    printf("No file is open\n");
                break;
            }
               
            case CMD_READ: {
                // parse byte count, then call read_file()
                int bytes_to_read; 

                if (parse_read_command(input, &bytes_to_read) != 0){
                    printf("Invalid READ command\n");
                    break; 
                }

                // calloc = allocates memory and initialize all bytes to 0 (extra byte holds \0)
                char *buffer = calloc((size_t)bytes_to_read + 1, sizeof(char)); // syntax = calloc(count, size)
                
                if (buffer == NULL){
                    printf("Memory allocation failed\n");
                    break;
                }
                
                int result = read_file(buffer, bytes_to_read);

                if (result == 0)
                    printf("%s\n", buffer);
                else
                    printf("READ failed\n");

                free(buffer);
                break;
            }
               
            case CMD_WRITE: {
                // parse byte count and data, then call write_file()
                int bytes_to_write;
                const char *data; 

                if (parse_write_command(input, &bytes_to_write, &data) != 0){
                    printf("Invalid WRITE command\n");
                    break;
                }

                int result = write_file(data, bytes_to_write); 
                if (result == 0)
                    printf("Written successfully\n");
                else
                    printf("WRITE failed\n");
                break;
            }
                
            case CMD_SEEK: {
                // parse position, then call seek_file()
                int position;
                if (parse_seek_command(input, &position) != 0) {
                    printf("Invalid SEEK command\n");
                    break;
                }

                int result = seek_file(position);

                if (result == 0)
                    printf("Position changed successfully\n");
                else
                    printf("Invalid seek position\n");
                break;
            }
                
            case CMD_DIR: {
                int result = list_directory();
                if (result != 0)
                    printf("DIR failed\n");
                break;
            }
                
            case CMD_CD: {
                // parse name, then call change_directory()
                char name[9];

                if (parse_cd_command(input, name) != 0) {
                    printf("Invalid CD command\n");
                    break;
                }

                int result = change_directory(name);

                if (result == 0)
                    printf("Directory changed successfully\n");
                else
                    printf("Cannot change directory\n");
                break;
            }

            case CMD_ROOT: {
                go_to_root();
                printf("Returned to root directory\n");
                break;
            }
                
            case CMD_EXIT: {
                printf("Exiting...\n");
                cleanup_disk();
                return 0;
            }  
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
parsers - parse the user input and validate according to the command
    - parse_create_command()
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
static int pmarse_read_comand(const char *input, int *bytes_to_read){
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
static int parse_seek_command(const char *input, int *position) {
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
static int parse_cd_command(const char *input, char *name) {
    char command[16];
    char extra;

    if (input == NULL || name == NULL)
        return -1;

    int fields = sscanf(input, "%15s %8s %c", command, name, &extra);

    if (fields != 2 || strcmp(command, "CD") != 0)
        return -1;

    return 0;
}
