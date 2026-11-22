1. Introduction
In this project, you will implement a simplified file system in C. The file system will be stored in memory and will simulate the organization of a disk. You will implement directory entries, file data sectors, free-space management, and commands for creating, deleting, opening, closing, reading, and writing files. The system must also support subdirectories.

The project applies the file-system concepts discussed in Chapters 13 and 14 of Operating System Concepts. You must use C structures, a union, arrays, pointers, and linked lists. You may use the standard C library for input, output, memory allocation, and string handling. Do not use the host operating system's file functions to implement the files stored in your simulated disk.

2. Disk Organization
The simulated disk consists of 100 sectors numbered from 0 through 99. Each sector must occupy 512 bytes. Sector 0 is reserved for the root directory. Sectors 1 through 99 are initially free and may later be allocated to regular files, subdirectories, or extensions of a directory.

Disk specifications
Item	Requirement
Number of sectors	100
Sector numbers	0–99
Sector size	512 bytes
Root directory	sector[0]
Directory entries per directory sector	25
User data per file sector	504 bytes
Define an array named sector containing 100 elements of type union block:

union block sector[100];
Each array element represents one disk sector. A sector may contain a directory structure or a file-data structure. The union allows the same storage to be used for either purpose.

3. Sector Structure
Use the following union for the disk sectors:

union block { struct { int back; int frwd; int free; struct { char type; char name[9]; int link; short size; } dir[25]; } directory; struct { int backf; int frwdf; char userdata[504]; } data; };
The first structure represents a directory sector. The second represents a sector containing the contents of a regular file. The sector array must be declared after the union definition.

3.1 Directory sector
A directory sector contains three integer fields followed by 25 directory entries.

Directory sector fields
Field	Description
back	Sector number of the previous sector in the same directory.
frwd	Sector number of the next sector in the same directory.
free	Number of unused entries among the 25 entries in this sector.
dir[25]	Array of directory entries.
Use 0 in a forward link to indicate the end of a sector chain. Since sector 0 is the root directory, a backward link of 0 is also permitted when a sector's predecessor is the root directory.

Each directory entry has the following fields:

Directory entry fields
Field	Description
type	U for a regular file, D for a subdirectory, or F for an unused entry.
name	Null-terminated file or directory name, with a maximum of eight characters.
link	First data sector of a file or first directory sector of a subdirectory. A value of 0 for a regular file indicates that the file is empty and has no allocated data sector.
size	Size of a regular file in bytes. Use 0 for directory entries.
Initially, all 25 entries of the root directory must be marked F and the free field must be set to 25. Creating an entry decreases free by one; deleting an entry increases free by one. A directory sector that contains four occupied entries must have free equal to 21.

3.2 File-data sector
Each file-data sector contains two integer links and 504 bytes of data.

File-data sector fields
Field	Description
backf	Previous sector of the same file, or 0 if there is none.
frwdf	Next sector of the same file, or 0 if there is none.
userdata[504]	Actual file contents.
Suppose a file contains 1,200 bytes. Since one data sector holds 504 bytes, the file requires three sectors. If the file occupies sectors 5, 12, and 19, the links are:

sector[5] -> sector[12] -> sector[19] -> end
The first two sectors store 504 bytes each, and the last sector stores 192 bytes. The file's directory entry stores link = 5 and size = 1200.

3.3 Structure sizes
On the target platform, an integer must occupy 4 bytes and the directory-entry structure must occupy 20 bytes, including compiler alignment. Thus, 3 integers occupy 12 bytes and 25 directory entries occupy 500 bytes, giving 512 bytes for the directory sector. The file-data structure also occupies 512 bytes.

At the beginning of the program, use sizeof to verify the directory-entry and union sizes. If either size differs from the required value, report the problem and do not continue with an incorrect disk layout. Do not assume that the sum of individual field sizes is always equal to the size of a C structure.

4. Directory Organization
Your file system must support files and subdirectories. The root directory is always stored in sector[0]. When a subdirectory is created, allocate a free sector and initialize that sector with the directory structure. The parent directory entry for the subdirectory must have type D and its link must identify the newly allocated directory sector.

For example, suppose the disk contains the following:

ROOT A B DOCS C D PROJ E
One possible arrangement is shown below. Sector numbers are examples and need not be allocated in this order.

sector[0] — Root directory
Entry	Type	Name	Link	Size
0	U	A	5	600
1	U	B	9	300
2	D	DOCS	3	0
3	D	PROJ	4	0
4–24	F		0	0
sector[3] — DOCS directory
Entry	Type	Name	Link	Size
0	U	C	12	100
1	U	D	15	800
2–24	F		0	0
sector[4] — PROJ directory
Entry	Type	Name	Link	Size
0	U	E	20	200
1–24	F		0	0
In this example, the file A occupies two data sectors, 5 and 6; B occupies sector 9; C occupies sector 12; D occupies sectors 15 and 16; and E occupies sector 20. Directory sectors 0, 3, and 4 use the first structure of the union, while allocated file-data sectors use the second.

To access DOCS/C, the program begins in the root directory, finds DOCS, follows its link to sector 3, locates C, and follows its link to sector 12.

If one directory requires more than 25 entries, allocate an additional directory sector and connect it using back and frwd. This extends the same directory; it does not create a new subdirectory.

5. Free-Sector Management
Maintain a separate linked list containing the numbers of free disk sectors. This list must initially contain sector numbers 1 through 99. Sector 0 must never be added to the free list.

Use the following node structure:

struct nodeType { int info; struct nodeType *link; };
Each node stores one available sector number. Implement the following operations:

buildList: Create the initial list of available sector numbers.
Remove: Remove one free-sector number from the list and return that number for allocation.
Insert: Add a released sector number back to the free list.
When a sector is allocated, its number must be removed from the list. When a file is deleted, all its data sectors must be returned to the list. When an empty subdirectory is deleted, its directory sectors must also be returned. A sector must never be allocated to two different objects at the same time or appear more than once in the free list.

The free field in a directory sector is not the free-sector list. It counts unused entries within that particular directory sector.

6. File-System Initialization
At program startup, perform the following operations:

Verify the sizes of the directory entry and union.
Initialize sector[0] as the root directory.
Set its back and frwd fields to -1 and free to 25.
Mark all 25 directory entries F and initialize their other fields.
Create the free-sector linked list for sectors 1 through 99.
Set the current directory to the root directory.
Set the open-file state to indicate that no file is open.
Display a command prompt and accept commands until EXIT is entered.
Provide a function named initDir or an equivalent function that initializes any directory sector when it is allocated.

7. Required Commands
The program must accept and process the following commands. The examples below define the syntax to be supported. Names are limited to eight characters. A path component identifies a file or directory in the current directory unless a path is explicitly supplied.

7.1 CREATE
CREATE U A CREATE D DOCS
CREATE U creates an empty regular file and adds its entry to the current directory. Initially the new file has size 0 and link 0. Its first data sector is allocated when data is written. CREATE D allocates and initializes a directory sector and adds an entry of type D to the current directory. Duplicate names in the same directory must be rejected. If the current directory has no free entries, extend it with another directory sector when space is available.

7.2 DELETE
DELETE A
DELETE removes the specified regular file or empty subdirectory. For a regular file, follow the complete chain of data sectors and return every allocated sector to the free list. Mark its directory entry F and update the directory's free count. A directory may be deleted only if it contains no files or subdirectories. The root directory may not be deleted. Do not delete the currently open file.

7.3 OPEN
OPEN I A OPEN O A OPEN U A
OPEN makes a regular file available for reading or writing. Input mode I permits reading, output mode O permits writing, and update mode U permits both. Only one file may be open at a time. Set the initial file position to 0 for I and U. For O, set it to the end of the existing file so that writes append. A directory must not be opened as a regular file.

7.4 CLOSE
CLOSE
CLOSE ends access to the currently open file. Additional file operations require another OPEN command.

7.5 READ
READ 100
READ retrieves up to the requested number of bytes from the currently open file, beginning at the current file position. It must follow data-sector links when the read crosses a sector boundary, stop at the end of the file, and advance the file position by the number of bytes actually read. Only files opened in I or U mode may be read.

7.6 WRITE
WRITE 5 HELLO WRITE 6 WORLD
WRITE places the specified number of bytes at the current position of the open file. In the second example, the six bytes consist of a leading space followed by WORLD. The program must preserve spaces in the data, allocate additional sectors when necessary, connect the data-sector links, update the file position, and increase the file size when a write extends beyond the previous end of the file. Only files opened in O or U mode may be written.

Use a consistent command parser that distinguishes the byte count from the data. For this project, WRITE input may be limited to printable characters entered on one line. Reject a command if fewer data bytes are provided than requested.

7.7 SEEK
SEEK 600
SEEK changes the current byte position of the open file. Positions begin at zero. The program must permit positions from 0 through the current file size and reject values outside that range. For example, byte position 600 is located in the second data sector at offset 96 because each data sector stores 504 bytes. SEEK must not change the file size.

7.8 DIR
DIR
DIR displays the names and types of all occupied entries in the current directory and the sizes of regular files. If the directory occupies more than one sector, display entries from all linked directory sectors. Do not display entries marked F.

7.9 CD
CD DOCS
CD changes the current directory to the named subdirectory. Verify that the entry exists and has type D. Your program must allow navigation into nested subdirectories by issuing successive CD commands.

7.10 ROOT
ROOT
ROOT changes the current directory to sector 0.

7.11 EXIT
EXIT
EXIT terminates the program after releasing dynamically allocated management nodes.

8. Open-File Information
Maintain the information required for a single open file. At minimum, record whether a file is open, the location of its directory entry, its access mode, and its current byte position. This information must be updated by OPEN, READ, WRITE, SEEK, and CLOSE. File size and current file position are different values and must be maintained separately.

 

The file system allows only one file to be open at a time. Your program must maintain information about the currently open file, including whether a file is open, its location in the directory, its access mode, and its current file position.

When the OPEN command is executed, this information must be initialized. The READ and WRITE commands must update the current file position according to the number of bytes actually read or written. The SEEK command changes the current file position to the specified byte offset. The CLOSE command marks the file as closed.

The size of a file is stored in its directory entry and represents the total number of bytes in that file. The current file position indicates where the next READ or WRITE operation begins. These two values are different and must be maintained separately.

The open-file information is maintained internally by the program and does not need to be displayed to the user.