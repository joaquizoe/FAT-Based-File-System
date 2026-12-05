CSC 360 Programming Assignment 3
P3: A Simple File System (SFS)

Design & Implementation
1) diskinfo 
    Reads the superblock and displays information about the file system, including block size, block count,
    FAT location, and root directory location. It also examines information about the FAT entries to determine
    the number of free blocks, reserved blocks, and allocated blocks.

2) disklist
    Displays the contents of the root directory or a specified subdirectory. This program examines the status bits
    of each directory to determine if its a directory, regular file, or unused entry. Nested directories are accessed
    by following the specified path, and the directory blocks are accessed using th FAT chain.

3) diskget 
    Copies a given file from the disk image to the local directory. The program locates the file's directory entry and 
    follow the FAT chain to retrieve the file's contents.

4) diskput
    Copies a local file and puts it in the disk image. The program determines the number of blocks required, locates
    available blocks, writes the file contents, updates the FAT table, and creates a new directory entry containing the
    file's information.

Compilation & Usage
    Run the following command to compile all four programs: make

    Display the file system's information: ./diskinfo test.img

    List the root directory: ./disklist test.img 
    List a subdirectory: ./disklist test.img /sub_directory

    Extract a file: ./diskget test.img /sub_directory/foo.txt output.txt

    Insert a file: ./diskget test.img foo.txt /sub_directory/foo.txt

Implementation Decisions
    Manual bit shifting is used for byte ordering instead of the hton/ntoh functions. Duplicate file insertion is allowed
    by the current implementation. These implementation decisions were discussed with the TA.
