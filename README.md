# How to Run

1. On PowerShell, create the exe file:

` gcc -Wall -Wextra -Wpedantic src/main.c src/filesystem.c src/disk.c -Iinclude -o mini-file-system.exe `

2. Run the exe file:

` ./mini-file-system.exe `

# How to operate

- The program runs in a loop, and before each loop, it gives you the following prompt:

![FMS prompt](image.png)

- Enter the intended choice by their corresponding number (enter 1 for 'Create File')
- Follow the instructions for that particular transaction.