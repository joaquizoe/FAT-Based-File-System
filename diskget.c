#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIRECTORY_LENGTH 256

unsigned char superblock[512];

/* Super block's informations */
uint16_t block_size;
uint32_t block_count;
uint32_t fat_start;
uint32_t fat_block;
uint32_t root_dir_start;
uint32_t root_dir_block;

/* FAT's informations */
uint32_t free_block;
uint32_t reserved_block;
uint32_t allocated_block;

/* Function Declarations */
void super_block_info();
int tokenize(char **args, char *response);
uint32_t find_directory(FILE *disk, char *path);

int main(int argc, char *argv[]) {
    char *args[MAX_DIRECTORY_LENGTH];

    if(argc != 4) {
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

    int size = tokenize(args, argv[2]);
    int start_block = root_dir_start;

    for(int i = 0; i < size - 1; i++) {
        start_block = find_directory(disk, args[i]);

        if(start_block == 0) {
            printf("File not found.\n");
            exit(1);
        }
    }

    fseek(disk, block_size * start_block, SEEK_SET);

    




    return 0;
}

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

int tokenize(char **args, char *response) {
    int i = 0;
    char* token = strtok(response, "/");

    while(token != NULL) {
        args[i] = token;
        token = strtok(NULL, "/");
        i++;
    }

    return i;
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