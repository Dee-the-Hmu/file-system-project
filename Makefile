mini-file-system:
	gcc -Wall -Wextra -Wpedantic src/main.c src/filesystem.c src/disk.c -Iinclude -o mini-file-system