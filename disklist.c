/**
 * @brief P3: A Simple File System (SFS)
 * @author Joaqui Zoe Santiago
 * @date November 22, 2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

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
void directory_info(FILE *disk, uint32_t start_block, uint32_t dir_blocks);
uint32_t find_directory(FILE *disk, uint32_t start_block, char *path, uint32_t *dir_blocks);
uint32_t get_next_block(FILE *disk, uint32_t current_block);

int main(int argc, char *argv[]) {
    if(argc != 2 && argc != 3) {
        printf("Wrong number of arguments.\n");
        exit(1);
    }

    /* Open the file */
    FILE *disk = fopen(argv[1], "rb");
    if(disk == NULL) {
        perror("fopen");
        exit(1);
    }

    /* Read binary data from disk and store it in superblock */
    /* Source: https://www.geeksforgeeks.org/c/fread-function-in-c/ */
    if(fread(superblock, 1, 512, disk) != 512) {
        perror("fread");
        fclose(disk);
        exit(1);
    }

    /* Retrieve the super block's information */
    super_block_info();

    /* Tokenize the path given. If no path given, assume root directory */
    uint32_t start_block = root_dir_start;
    uint32_t dir_blocks = root_dir_block;

    if(argc == 3) {
        char *token = strtok(argv[2], "/");

        while(token != NULL) {
            /* Get the starting block of the directory and update dir_blocks through pointer */
            start_block = find_directory(disk, start_block, token, &dir_blocks);

            /* If start_block is 0, exit */
            if(start_block == 0) {
                printf("Directory not found!\n");
                fclose(disk);
                exit(1);
            }
            
            token = strtok(NULL, "/");  
        }
    }

    /* Print the directory's information */
    directory_info(disk, start_block, dir_blocks);

    /* Close the file */
    fclose(disk);

    return 0;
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
 * @brief Print the content of the directory by going through its blocks using the FAT
 * @param disk Pointer to the opened file
 * @param start_block Starting block of the directory
 * @param dir_blocks Number of blocks belonging to the directory
 */
void directory_info(FILE *disk, uint32_t start_block, uint32_t dir_blocks) {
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

            uint32_t file_size = ((uint32_t) entry[9] << 24) |
                                 ((uint32_t) entry[10] << 16) |
                                 ((uint32_t) entry[11] << 8) |
                                 entry[12];

            char filename[32];

            memcpy(filename, entry + 27, 31);
            filename[31] = '\0';

            uint16_t year = ((uint16_t) entry[13] << 8) |
                            entry[14];

            unsigned int month = entry[15];
            unsigned int day = entry[16];
            unsigned int hour = entry[17];
            unsigned int minute = entry[18];
            unsigned int second = entry[19];

            printf("%c %10u %30s %04u/%02u/%02u %02u:%02u:%02u\n",
                    type, file_size, filename, year, month, day, hour, minute, second);
        }

        if(i + 1 < dir_blocks) {
            current_block = get_next_block(disk, current_block);
        } 
    }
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