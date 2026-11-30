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

void super_block_info();
void directory_info(FILE *disk);
uint32_t find_directory(FILE *disk, char *path);

int main(int argc, char *argv[]) {
    if(argc != 2 && argc != 3) {
        printf("Too many or not enough arguments!\n");
        exit(1);
    }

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

    uint32_t start_block = root_dir_start;

    if(argc == 3) {
        start_block = find_directory(disk, argv[2] + 1);

        if(start_block == 0) {
            printf("Directory not found!\n");
            exit(1);
        }
    }

    /* Source: https://www.geeksforgeeks.org/cpp/fseek-in-c-with-example/ */
    fseek(disk, block_size * start_block, SEEK_SET);

    directory_info(disk);

    return 0;
}

/**
 * @brief Read the super block and retrieve its information
 */
void super_block_info() {
    /* Retrieve the block size */
    block_size = ((u_int16_t) superblock[8] << 8) | superblock[9];

    /* Retrieve the block count */
    block_count = ((u_int32_t) superblock[10] << 24) |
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

void directory_info(FILE *disk) {
    uint32_t entries_per_block = block_size / 64;

    for(uint32_t i = 0; i < root_dir_block * entries_per_block; i++) {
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
}

uint32_t find_directory(FILE *disk, char *path) {
    fseek(disk, block_size * root_dir_start, SEEK_SET);

    uint32_t entries_per_block = block_size / 64;

    for(uint32_t i = 0; i < root_dir_block * entries_per_block; i++) {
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
            uint32_t start_block = ((uint32_t) entry[1] << 24) |
                                   ((uint32_t) entry[2] << 16) |
                                   ((uint32_t) entry[3] << 8) |
                                   entry[4];

            return start_block;
        }
    }
    
    return 0;
}