/**
 * @brief P3: A Simple File System (SFS) 
 * @author Joaqui Zoe Santiago
 * @date November 30, 2026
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
uint32_t find_directory(FILE *disk, uint32_t start_block, char *path, uint32_t *dir_blocks);
uint32_t get_next_block(FILE *disk, uint32_t current_block);
uint32_t find_free_blocks(FILE *disk, uint32_t blocks_needed, uint32_t *free_blocks);
long find_unused_directory(FILE *disk, uint32_t start_block, uint32_t dir_blocks);
void put_file(FILE *disk, FILE *input, uint32_t input_size, uint32_t found, uint32_t *free_blocks);

int main(int argc, char *argv[]) {
    if(argc != 4) {
        printf("Too many or not enough arguments!\n");
        exit(1);
    }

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
    if(token == NULL) {
        printf("File not found.\n");
        fclose(disk);
        exit(1);
    }

    char *next_token = strtok(NULL, "/");

    while(next_token != NULL) {
        start_block = find_directory(disk, start_block, token, &dir_blocks);

        if(start_block == 0) {
            printf("File not found.\n");
            fclose(disk);
            exit(1);
        }

        token = next_token;
        next_token = strtok(NULL, "/");
    }

    char *file_name = token;

    /* Find enough free blocks with respect to blocks needed */
    uint32_t free_blocks[blocks_needed > 0 ? blocks_needed : 1];

    uint32_t found = find_free_blocks(disk, blocks_needed, free_blocks);

    if(found < blocks_needed) {
        printf("Not enough free blocks.\n");
        fclose(disk);
        fclose(input);
        exit(1);
    }

    /* Locate an unused directory entry */
    long entry_position = find_unused_directory(disk, start_block, dir_blocks);

    if(entry_position == -1) {
        printf("No free directory entries.\n");
        fclose(disk);
        fclose(input);
        exit(1);
    }

    put_file(disk, input, input_size, found, free_blocks);

    fclose(disk);
    fclose(input);

    exit(0);
}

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