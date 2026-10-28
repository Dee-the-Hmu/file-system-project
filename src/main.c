/*
orchestrates filesystem and user interface
*/

#include "filesystem.h"
#include <stdio.h> //for EOF 
#include <string.h>
#include <ctype.h> //for isspace(), isalpha()
#include <stdbool.h>
#include <string.h> //for strcpy()

static void display_menu(void);
static int get_user_menu_choice(void);
static void discard_rest_of_user_input(void);

static void handle_create_file(void);
static void handle_write_file(void);
static void handle_read_file(void);
static void handle_delete_file(void);


/*
- init file (init disk in there)
-  int choice = 0
- while(choice != 6)
    - get users choice 
    - call respective function


*/
int main(void){
    init_filesystem(); 
    int choice = 0; 

    while (true){
        display_menu();
        choice = get_user_menu_choice(); 

        switch (choice){
            case -1:
                printf("Invalid choice. Please enter 1-6\n");
                break;
            case 1: //create file
                handle_create_file();
                break; 
            case 2: //write file
                handle_write_file();
                break; 
            case 3: //read file
                handle_read_file();
                break; 
            case 4: //delete file
                handle_delete_file();
                break; 
            case 5: // list file
                list_files(); 
                break; 
            case 6: //exit 
                printf("Exiting...");
                return 0; 
        }
    }// end of while loop 

} //end of main

//helpers 
static void display_menu(void){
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
static int get_user_menu_choice(void){
    int choice; 

    //scanf() returns 1 if it successfully reads 1 integer
    // if scanf() fails, we MUST discard everything remaining on this input line
    if( scanf("%d", &choice) != 1){

        //discard
        discard_rest_of_user_input(); 
        return -1; 
    }

    //also discard even if we can read the choice since scanf() reads the integer only, not the rest of the line
    //make sure each input operation starts with a clean stdin buffer
    discard_rest_of_user_input(); 
    
    if (choice < 1 || choice > 6)
        return -1; 

    return choice; 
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
static int get_filename(char *filename){

    char user_input[MAX_FILENAME + 1]; //33 bytes (will get rid of the \n to have 32 bytes limit) = up to 31 filename chars + '\n' + '\0'
    
    printf("Enter filename (MAX 31 characters): "); 
    if ( fgets(user_input, sizeof(user_input), stdin) != NULL) { // syntax = fgets(destination, max_size, input_source);

        //if longer than 32 chars, reject 
        //filename must be less than 32 characters with \n at the end 
        if ( strchr(user_input, '\n') == NULL) { //strchr(string, char) = returns a ptr to the character (if no \n, userinput is too long)
            printf("Filename is too long!\n");

            //discard the rest
            discard_rest_of_user_input(); 
            return -2; //user error (file name too long)
        }

        //only after checking \n is within the 31 char length, sub it with \0 to mark the end of the filename (a C string)
        //*** if a user presses Enter at the end, we must substitute that first \n with \0 
        user_input[strcspn(user_input, "\n")] = '\0'; //syntax = strcspn(string, characters_to_find)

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
            printf("First character must be a letter!");
            return -2; 
        }
        strcpy(filename, user_input); //copy validated filename (max 31 characters + \0)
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
