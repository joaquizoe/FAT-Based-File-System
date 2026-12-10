/**
 * @brief P3: A Simple File System (SFS)
 * @author Joaqui Zoe Santiago
 * @date December 7, 2026
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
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
uint32_t find_file(FILE *disk, uint32_t start_block, char *path, uint32_t dir_blocks, uint32_t *file_blocks, long *entry_offset);
void free_file_blocks(FILE *disk, uint32_t file_start, uint32_t file_blocks);
uint32_t get_next_block(FILE *disk, uint32_t current_block);
void delete_entry(FILE *disk, long entry_offset);

int main(int argc, char *argv[]) {
    if(argc != 3) {
        printf("Wrong number of arguments.\n");
        exit(1);
    }

    /* Open the file */
    FILE *disk = fopen(argv[1], "rb+");
    if(disk == NULL) {
        perror("fopen");
        exit(1);
    }

    /* Read binary data from disk and store it in superblock */
    if(fread(superblock, 1, 512, disk) != 512) {
        perror("fread");
        fclose(disk);
        exit(1);
    }

    /* Retrieve the super block's information */
    super_block_info();

    /* Tokenize the path given */
    uint32_t start_block = root_dir_start;
    uint32_t dir_blocks = root_dir_block;

    char *token = strtok(argv[2], "/");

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

     /* Find the starting block of the file and update file_blocks and entry_offset through pointer */
    uint32_t file_blocks;
    long entry_offset;

    uint32_t file_start = find_file(disk, start_block, file_name, dir_blocks, &file_blocks, &entry_offset);

    /* If the file is not found, exit */
    if(file_start == 0xFFFFFFFF) {
        printf("File not found.\n");
        fclose(disk);
        exit(1);
    }

    /* Free the file blocks by setting FAT entries to 0 */
    free_file_blocks(disk, file_start, file_blocks);

    /* Set the directory entry status to 0 */
    delete_entry(disk, entry_offset);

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
 * @brief Find the file by searching through directory entries
 * @param disk Pointer to the opened file
 * @param start_block Starting block of the directory
 * @param path Name of the file to find 
 * @param dir_blocks Number of blocks belonging to the directory
 * @param file_blocks Number of blocks belonging to the file
 * @param entry_offset Byte offset of the directory entry 
 * @return Starting block of the file if found, 0xFFFFFFFF otherwise
 */
uint32_t find_file(FILE *disk, uint32_t start_block, char *path, uint32_t dir_blocks, uint32_t *file_blocks, long *entry_offset) {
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

            char filename[32];

            memcpy(filename, entry + 27, 31);
            filename[31] = '\0';

            if(strcmp(filename, path) == 0 && type == 'F') {
                uint32_t found_block = ((uint32_t) entry[1] << 24) |
                                       ((uint32_t) entry[2] << 16) |
                                       ((uint32_t) entry[3] << 8) |
                                       entry[4];

                *file_blocks = ((uint32_t) entry[5] << 24) |
                              ((uint32_t) entry[6] << 16) |
                              ((uint32_t) entry[7] << 8) |
                              entry[8];
                
                *entry_offset = current_block * block_size + j * 64;

                return found_block;
            }
        }

        if(i + 1 < dir_blocks) {
            current_block = get_next_block(disk, current_block);
        }
    }

    return 0xFFFFFFFF;
}

/**
 * @brief Free all of the blocks belonging to the deleted file by setting their FAT entries to 0
 * @param disk Pointer to the opened file
 * @param file_start Starting block of the file
 * @param file_blocks Number of blocks belonging to the file
 */
void free_file_blocks(FILE *disk, uint32_t file_start, uint32_t file_blocks) {
    uint32_t current_block = file_start;
    uint32_t free_value = 0x00000000;

    for(uint32_t i = 0; i < file_blocks; i++) {
        uint32_t next_block = get_next_block(disk, current_block);

        fseek(disk, fat_start * block_size + current_block * 4, SEEK_SET);

        fwrite(&free_value, 4, 1, disk);

        current_block = next_block;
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

/**
 * @brief Set the status of the directory entry to 0 to mark it as unused
 * @param disk Pointer to the opened file
 * @param entry_offset Byte offset of the directory entry 
 */
void delete_entry(FILE *disk, long entry_offset) {
    uint32_t status = 0x00000000;

    fseek(disk, entry_offset, SEEK_SET);

    fwrite(&status, 1, 1, disk);
}