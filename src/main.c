#include "filesystem.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NAME_LIMIT 8

enum menu_choice {
    MENU_INVALID = -1,
    MENU_CREATE = 1,
    MENU_WRITE = 2,
    MENU_READ = 3,
    MENU_DELETE = 4,
    MENU_LIST = 5,
    MENU_EXIT = 6
};

static void display_menu(void);
static enum menu_choice get_user_menu_choice(void);
static void discard_rest_of_user_input(void);
static int get_filename(char *filename);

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

        switch (get_user_menu_choice()) {
            case MENU_INVALID:
                printf("Invalid choice. Please enter 1-6\n");
                break;
            case MENU_CREATE:
                handle_create_file();
                break;
            case MENU_WRITE:
                handle_write_file();
                break;
            case MENU_READ:
                handle_read_file();
                break;
            case MENU_DELETE:
                handle_delete_file();
                break;
            case MENU_LIST:
                list_files();
                break;
            case MENU_EXIT:
                printf("Exiting...");
                return 0;
        }
    }
}

static void display_menu(void)
{
    printf("\n");
    printf("=================================\n");
    printf("       FILE MANAGEMENT SYSTEM\n");
    printf("=================================\n");
    printf("1. Create File\n");
    printf("2. Write File\n");
    printf("3. Read File\n");
    printf("4. Delete File\n");
    printf("5. List Files\n");
    printf("6. Exit\n");
    printf("---------------------------------\n");
    printf("Enter choice: ");
}

/*
get user's choice 
    returns
        -1 invalid input or invalid choice
        else user's choice
*/
static enum menu_choice get_user_menu_choice(void)
{
    int choice; 

    //scanf() returns 1 if it successfully reads 1 integer
    // if scanf() fails, we MUST discard everything remaining on this input line
    if( scanf("%d", &choice) != 1){

        //discard
        discard_rest_of_user_input(); 
        return MENU_INVALID;
    }

    //also discard even if we can read the choice since scanf() reads the integer only, not the rest of the line
    //make sure each input operation starts with a clean stdin buffer
    discard_rest_of_user_input(); 
    
    if (choice < MENU_CREATE || choice > MENU_EXIT)
        return MENU_INVALID;

    return (enum menu_choice)choice;
}

/* 
Get filename 
a valid filename 
    - not empty 
    - max 31 characters 
    - no spaces 
    - must start with a letter

return 
    -2 user error 
    -1 fgets fail 
    0 success

fgets() returns 
    -NULL if failted to read or reached EOF before reading anything
    - not NULL = successful read 
strchr(string, char) returns 
    - a ptr to the character (if no \n, userinput is too long)
strcspn(string, characters_to_find) returns 
    - the index of the char 
    - if that char don't exist, returns the length of the string

isalpha() and isspace() require the value to be either EOF or "unsigned char" (hence the casting)

*/
static int get_filename(char *filename)
{
    char user_input[NAME_LIMIT + 2];
    
    printf("Enter filename (MAX %d characters): ", NAME_LIMIT);
    if (fgets(user_input, sizeof(user_input), stdin) != NULL) {

        if (strchr(user_input, '\n') == NULL) {
            printf("Filename is too long!\n");
            discard_rest_of_user_input(); 
            return -2;
        }

        user_input[strcspn(user_input, "\n")] = '\0';

        //if empty, reject 
        if (user_input[0] == '\0'){
            printf("Filename cannot be empty!\n");
            return -2; //user error (empty filename)
        }
        //if includes any other spaces, tabes, newlines, reject 
        //if the first char is not a letter, reject 
        for (int i = 0; user_input[i] != '\0'; i++){
            if(isspace((unsigned char)user_input[i]) ) {
                printf("Invalid filename!\n");
                return -2; 
            }
        }
        //if not start with a letter, reject
        if (!isalpha((unsigned char)user_input[0])){
            printf("First character must be a letter!\n");
            return -2; 
        }
        strcpy(filename, user_input); // copy the validated, null-terminated name
        return 0; 
    }
    return -1; //fgets() fails 
}

/*
whenever user enters excessive chars on the current line, we MUST consume them even if we don't use them 
    - '\n' → user pressed Enter
    - EOF → input stream ended
*/
static void discard_rest_of_user_input(void){
    int c; 
    while( (c = getchar()) != '\n' && c != EOF); //getchar() consumes 1 char at a time and returns EOF when there is no input
}

/*
handle creating a file
- get the filename
- try to create the file
- handle the different create_file error codes
*/
static void handle_create_file(void){

    char filename[MAX_FILENAME];

    if(get_filename(filename) != 0) { //-2 user error, -1 fgets fail, 0 success
        return; 
    }

    int create_file_return = create_file(filename);
    if (create_file_return == -1){
        printf("No available space\n");
    }
    else if (create_file_return == -2){
        printf("filename already exist\n");
    }
    else {
        printf("File created successfully\n");
    }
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
    //get filename
    char filename[MAX_FILENAME];
    if (get_filename(filename) != 0) 
        return; 

    //create a buffer 
    char buffer[MAX_FILE_SIZE + 1];
    char each_line_buffer[256];

    buffer[0] = '\0'; //buffer = initially unintialized, this makes an empty C string for strcat() to append

    //get user's input
    bool finished_reading = false;

    printf("Enter file contents.\n");
    printf("Type :wq on a new line when finished: \n");

    while (fgets(each_line_buffer, sizeof(each_line_buffer), stdin) != NULL){

        if (strcmp(each_line_buffer, ":wq\n") == 0){
            finished_reading = true; 
            break;
        }

        //make sure it don't exceed the max file size
        if (strlen(buffer) + strlen(each_line_buffer) > MAX_FILE_SIZE){
            printf("File exceeds maximun size!\n");
            return; 
        }

        strcat(buffer, each_line_buffer);
    }

    if(!finished_reading){
        printf("Error reading file content\n");
        return; 
    }

    int write_file_return = write_file(filename, buffer);

    if (write_file_return == 0){
        printf("File written successfully\n");
    }
    else if (write_file_return == -2){
        printf("Error writing the file: not enough memory/free block\n");
    }
    else if (write_file_return == -3){
        printf("File does not exist\n");
    }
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
    char filename[MAX_FILENAME];

    if (get_filename(filename) != 0) 
        return; 

    int file_size_return = get_file_size(filename);
    if( file_size_return == -1){
        printf("file does not exist\n");
        return; 
    }

    //create a large enough buffer 
    char buffer[file_size_return + 1]; // +1 for '\0'

    int read_file_return = read_file(filename, buffer);
    if (read_file_return == -2){
        printf("File Reading Error: corrupted block chain\n");
    }
    
    else if (read_file_return == 0){
        printf("\n--- %s ---\n", filename);
        printf("%s\n", buffer);
        printf("-------------\n");
    }
}

/*
handle delete file
- get file name 
- delete the file
*/
static void handle_delete_file(void){
    char filename[MAX_FILENAME];

    if (get_filename(filename) != 0) 
        return; 

    int delete_file_return = delete_file(filename);

    if (delete_file_return == -1){
        printf("File does not exist\n");
    }
    else if (delete_file_return == -2){
        printf("Error deleting file: corrupted block chain\n");
    }
    else {
        printf("File successfully deleted\n");
    }
}
