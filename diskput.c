/**
 * @brief P3: A Simple File System (SFS) 
 * @author Joaqui Zoe Santiago
 * @date November 30, 2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

unsigned char superblock[512];

/* Super block's informations */
uint16_t block_size;
uint32_t block_count;
uint32_t fat_start;
uint32_t fat_block;
uint32_t root_dir_start;
uint32_t root_dir_block;

/* Function Declarations */
void super_block_info();
uint32_t find_directory(FILE *disk, uint32_t start_block, char *path, uint32_t *dir_blocks);
uint32_t get_next_block(FILE *disk, uint32_t current_block);
uint32_t find_free_blocks(FILE *disk, uint32_t blocks_needed, uint32_t *free_blocks);
long find_unused_directory(FILE *disk, uint32_t start_block, uint32_t dir_blocks);
void put_file(FILE *disk, FILE *input, uint32_t input_size, uint32_t found, uint32_t *free_blocks);
void update_fat(FILE *disk, uint32_t found, uint32_t *free_blocks);
void create_directory_entry(FILE *disk, long entry_position, char *file_name, uint32_t start_block, uint32_t found, uint32_t input_size);

int main(int argc, char *argv[]) {
    if(argc != 4) {
        printf("Wrong number of arguments.\n");
        exit(1);
    }

    /* Open the file */
    FILE *disk = fopen(argv[1], "rb+");
    if(disk == NULL) {
        perror("fopen");
        exit(1);
    }

    FILE *input = fopen(argv[2], "rb");

    /* If file doesn't exist in the current directory, exit */
    if(input == NULL) {
        printf("File not found.\n");
        exit(1);
    }

    /* Get the input file's size */
    fseek(input, 0, SEEK_END);

    uint32_t input_size = ftell(input);

    fseek(input, 0, SEEK_SET);

    /* Read binary data from disk and store it in superblock */
    /* Source: https://www.geeksforgeeks.org/c/fread-function-in-c/ */
    if(fread(superblock, 1, 512, disk) != 512) {
        perror("fread");
        fclose(disk);
        exit(1);
    }

    /* Retrieve the super block's information */
    super_block_info();

    /* Calculates the number of blocks needed */
    uint32_t blocks_needed = input_size / block_size;

    if(input_size % block_size != 0) {
        blocks_needed++;
    }

    /* Tokenize the path given */
    uint32_t start_block = root_dir_start;
    uint32_t dir_blocks = root_dir_block;

    char *token = strtok(argv[3], "/");

    /* If no token found, exit */
    if(token == NULL) {
        printf("File not found.\n");
        fclose(disk);
        exit(1);
    }

    char *next_token = strtok(NULL, "/");

    /* Traverse the directories unti the last token is reached */
    while(next_token != NULL) {
        /* Get the starting block of the directory and update dir_blocks through pointer */
        start_block = find_directory(disk, start_block, token, &dir_blocks);

        /* If start_block is 0, exit */
        if(start_block == 0) {
            printf("File not found.\n");
            fclose(disk);
            exit(1);
        }

        token = next_token;
        next_token = strtok(NULL, "/");
    }

    /* The last token is the file name */
    char *file_name = token;

    /* Find enough free blocks with respect to blocks needed */
    uint32_t free_blocks[blocks_needed > 0 ? blocks_needed : 1];

    uint32_t found = find_free_blocks(disk, blocks_needed, free_blocks);

    /* If not enough blocks, exit */
    if(found < blocks_needed) {
        printf("Not enough free blocks.\n");
        fclose(disk);
        fclose(input);
        exit(1);
    }

    /* Locate an unused directory entry */
    long entry_position = find_unused_directory(disk, start_block, dir_blocks);

    /* If no unused directory entry found, exit */
    if(entry_position == -1) {
        printf("No free directory entries.\n");
        fclose(disk);
        fclose(input);
        exit(1);
    }

    /* If the file name exceeds 30 characters, exit */
    if(strlen(file_name) > 30) {
        printf("File name is too long.\n");
        fclose(disk);
        fclose(input);
        exit(1);
    }

    /* Write the file to the free blocks */
    put_file(disk, input, input_size, found, free_blocks);

    /* Update the FAT to link the allocated blocks */
    update_fat(disk, found, free_blocks);

    /* Get the startign block of the file, 0 if file is empty */
    uint32_t file_start = found > 0 ? free_blocks[0] : 0;

    /* Create directory entry for the file */
    create_directory_entry(disk, entry_position, file_name, file_start, found, input_size);

    /* Close the files */
    fclose(disk);
    fclose(input);

    exit(0);
}

/**
 * @brief Read the super block and retrieve its information
 */
void super_block_info() {
    /* Retrieve the block size */
    block_size = ((uint16_t) superblock[8] << 8) | superblock[9];

    /* Retrieve the block count */
    block_count = ((uint32_t) superblock[10] << 24) |
                  ((uint32_t) superblock[11] << 16) |
                  ((uint32_t) superblock[12] << 8) |
                  superblock[13];

    /* Retrieve the start of FAT */                            
    fat_start = ((uint32_t) superblock[14] << 24) |
                ((uint32_t) superblock[15] << 16) |
                ((uint32_t) superblock[16] << 8) |
                superblock[17];

    /* Retrieve the number of FAT blocks */                         
    fat_block = ((uint32_t) superblock[18] << 24) |
                ((uint32_t) superblock[19] << 16) |
                ((uint32_t) superblock[20] << 8) |
                superblock[21];
    
    /* Retrieve the start of root directory */
    root_dir_start = ((uint32_t) superblock[22] << 24) |
                     ((uint32_t) superblock[23] << 16) |
                     ((uint32_t) superblock[24] << 8) |
                     superblock[25];  
    
    /* Retrieve the number of root directory blocks */                              
    root_dir_block = ((uint32_t) superblock[26] << 24) |
                     ((uint32_t) superblock[27] << 16) |
                     ((uint32_t) superblock[28] << 8) |
                     superblock[29];        
}

/**
 * @brief Find the directory by searching through directory entries
 * @param disk Pointer to the opened file
 * @param start_block Starting block of the directory
 * @param path Name of the directory to find 
 * @param dir_blocks Pointer to the number of blocks belonging to the directory
 * @return Starting block of the directory if found, 0 otherwise
 */
uint32_t find_directory(FILE *disk, uint32_t start_block, char *path, uint32_t *dir_blocks) {
    uint32_t entries_per_block = block_size / 64;
    uint32_t current_block = start_block;

    for(uint32_t i = 0; i < *dir_blocks; i++) {
        fseek(disk, current_block * block_size, SEEK_SET);

        for(uint32_t j = 0; j < entries_per_block; j++) {
            unsigned char entry[64];

            if(fread(entry, 1, 64, disk) != 64) {
                perror("fread");
                fclose(disk);
                exit(1);
            }

            unsigned char status = entry[0];

            if((status & 0x01) == 0) {
                continue;
            }

            char type;

            if(status & 0x02) {
                type = 'F';
            } else if(status & 0x04) {
                type = 'D';
            } else {
                continue;
            }

            char filename[32];

            memcpy(filename, entry + 27, 31);
            filename[31] = '\0';

            if(strcmp(filename, path) == 0 && type == 'D') {
                uint32_t found_block = ((uint32_t) entry[1] << 24) |
                                       ((uint32_t) entry[2] << 16) |
                                       ((uint32_t) entry[3] << 8) |
                                       entry[4];

                *dir_blocks = ((uint32_t) entry[5] << 24) |
                              ((uint32_t) entry[6] << 16) |
                              ((uint32_t) entry[7] << 8) |
                              entry[8];

                return found_block;
            }
        }

        if(i + 1 < *dir_blocks) {
            current_block = get_next_block(disk, current_block);
        }
    }

    return 0;
}

/**
 * @brief Get the next block through the FAT 
 * @param disk Pointer to the opened file
 * @param current_block The current block 
 * @return The next block number stored in the FAT
 */
uint32_t get_next_block(FILE *disk, uint32_t current_block) {
    unsigned char entry[4];

    fseek(disk, fat_start * block_size + current_block * 4, SEEK_SET);

    if(fread(entry, 1, 4, disk) != 4) {
        perror("fread");
        fclose(disk);
        exit(1);
    }

    return ((uint32_t) entry[0] << 24) |
           ((uint32_t) entry[1] << 16) |
           ((uint32_t) entry[2] << 8) |
           entry[3];
}

/**
 * @brief Find an unused directory entry 
 * @param disk Pointer to the opened file
 * @param start_block Starting block of the directory
 * @param dir_blocks Number of blocks belonging to the directory
 * @return Byte offset of the unused directory entry if found, -1 otherwise 
 */
long find_unused_directory(FILE *disk, uint32_t start_block, uint32_t dir_blocks) {
    uint32_t entries_per_block = block_size / 64;
    uint32_t current_block = start_block;

    for(uint32_t i = 0; i < dir_blocks; i++) {
        fseek(disk, current_block * block_size, SEEK_SET);

        for(uint32_t j = 0; j < entries_per_block; j++) {
            unsigned char entry[64];

            if(fread(entry, 1, 64, disk) != 64) {
                perror("fread");
                fclose(disk);
                exit(1);
            }

            if((entry[0] & 0x01) == 0) {
                return ftell(disk) - 64;
            }
        }

        if(i + 1 < dir_blocks) {
            current_block = get_next_block(disk, current_block);
        }
    }

    return -1;
}

/**
 * @brief Find enough free blocks that the file needs
 * @param disk Pointer to the opened file
 * @param blocks_needed Number of blocks needed to store the file
 * @param free_blocks Array to store the block numbers of the free blocks found
 * @return Number of free blocks found
 */
uint32_t find_free_blocks(FILE *disk, uint32_t blocks_needed, uint32_t *free_blocks) {
    uint32_t found = 0;

    for(uint32_t i = 0; i < block_count && found < blocks_needed; i++) {
        if(get_next_block(disk, i) == 0x00000000) {
            free_blocks[found] = i;
            found++;
        }
    }

    return found;
}

/**
 * @brief Write the input file to the free blocks on disk
 * @param disk Pointer to the opened file
 * @param input Pointer to the opened input file 
 * @param input_size Size of the input file
 * @param found Number of free blocks found
 * @param free_blocks Array containing the block numbers of the free blocks found
 */
void put_file(FILE *disk, FILE *input, uint32_t input_size, uint32_t found, uint32_t *free_blocks) {
    uint32_t remaining_bytes = input_size;
    unsigned char buffer[block_size];

    for(uint32_t i = 0; i < found; i++) {
        uint32_t bytes_to_write = block_size;

        if(remaining_bytes < block_size) {
            bytes_to_write = remaining_bytes;
        }

        if(fread(buffer, 1, bytes_to_write, input) != bytes_to_write) {
            perror("fread");
            fclose(disk);
            fclose(input);
            exit(1);
        }
        
        fseek(disk, free_blocks[i] * block_size, SEEK_SET);

        if(fwrite(buffer, 1, bytes_to_write, disk) != bytes_to_write) {
            perror("fwrite");
            fclose(disk);
            fclose(input);
            exit(1);
        }

        remaining_bytes -= bytes_to_write;
    }
}

/**
 * @brief Update the FAT by linking the allocated blocks of the file 
 * @param disk Pointer to the opened file
 * @param found Number of free blocks found
 * @param free_blocks Array containing the block numbers of the free blocks found
 */
void update_fat(FILE *disk, uint32_t found, uint32_t *free_blocks) {
    for(uint32_t i = 0; i < found; i++) {
        uint32_t next_block;

        next_block = i + 1 < found ? free_blocks[i + 1] : 0xFFFFFFFF;

        unsigned char entry[4];

        entry[0] = (next_block >> 24) & 0xFF;
        entry[1] = (next_block >> 16) & 0xFF;
        entry[2] = (next_block >> 8) & 0xFF;
        entry[3] = next_block & 0xFF;

        fseek(disk, fat_start * block_size + free_blocks[i] * 4, SEEK_SET);

        if(fwrite(entry, 1, 4, disk) != 4) {
            perror("fwrite");
            fclose(disk);
            exit(1);
        }
    }
}

/**
 * @brief Create a directory entry for the file
 * @param disk Pointer to the opened file
 * @param entry_position Byte offset of the unused directory entry 
 * @param file_name Name of the file
 * @param start_block Starting block of the directory
 * @param found Number of free blocks found
 * @param input_size Size of the input file 
 */
void create_directory_entry(FILE *disk, long entry_position, char *file_name, uint32_t start_block, uint32_t found, uint32_t input_size) {
    unsigned char entry[64] = {0};

    /* Status */
    entry[0] = 0x03;

    /* Starting Block */
    entry[1] = (start_block >> 24) & 0xFF;
    entry[2] = (start_block >> 16) & 0xFF;
    entry[3] = (start_block >> 8) & 0xFF;
    entry[4] = start_block & 0xFF;

    /* Number of Blocks */
    entry[5] = (found >> 24) & 0xFF;
    entry[6] = (found >> 16) & 0xFF;
    entry[7] = (found >> 8) & 0xFF;
    entry[8] = found & 0xFF;

    /* File Size */
    entry[9] = (input_size >> 24) & 0xFF;
    entry[10] = (input_size >> 16) & 0xFF;
    entry[11] = (input_size >> 8) & 0xFF;
    entry[12] = input_size & 0xFF;

    /* Create Time */
    /* Source: https://www.w3schools.com/c/c_date_time.php */
    time_t now = time(NULL);
    struct tm *date = localtime(&now);

    uint16_t year = date->tm_year + 1900;

    entry[13] = (year >> 8) & 0xFF;
    entry[14] = year & 0xFF;
    entry[15] = date->tm_mon + 1;
    entry[16] = date->tm_mday; 
    entry[17] = date->tm_hour;
    entry[18] = date->tm_min;
    entry[19] = date->tm_sec;

    /* Modify Time */
    memcpy(entry + 20, entry + 13, 7);

    /* File Name */
    memcpy(entry + 27, file_name, strlen(file_name) + 1);

    /* Unused */
    memset(entry + 58, 0xFF, 6);

    fseek(disk, entry_position, SEEK_SET);

    if(fwrite(entry, 1, 64, disk) != 64) {
         perror("fwrite");
        fclose(disk);
        exit(1);
    }
}