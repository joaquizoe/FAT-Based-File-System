/**
 * @brief P3: A Simple File System (SFS)
 * @author Joaqui Zoe Santiago
 * @date November 21, 2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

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
void fat_info(FILE *disk);
void print_info();

int main(int argc, char *argv[]) {
    if(argc != 2) {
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

    /* Source: https://www.geeksforgeeks.org/cpp/fseek-in-c-with-example/ */
    fseek(disk, block_size * fat_start, SEEK_SET);

    /* Retrieve the FAT's information */
    fat_info(disk);

    /* Print super block and FAT's information */
    print_info();

    /* Close the file */
    fclose(disk);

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

/**
 * @brief Use super block's information to read the FAT
 * @param disk The file containing the binary data 
 */
void fat_info(FILE *disk) {
    for(uint32_t i = 0; i < block_count; i++) {
        unsigned char entry[4];
        
        if(fread(entry, 1, 4, disk) != 4) {
            perror("fread");
            fclose(disk);
            exit(1);
        }

        uint32_t value = ((uint32_t) entry[0] << 24) |
                         ((uint32_t) entry[1] << 16) |
                         ((uint32_t) entry[2] << 8) |
                         entry[3];

        if(value == 0) {
            free_block++;
        } else if(value == 1) {
            reserved_block++;
        } else {
            allocated_block++;
        }
    }
}

/**
 * @brief Print the super block and FAT's information
 */
void print_info() {
    /* Print the super block information */
    printf("Super block information\n");
    printf("Block size: %u\n", (unsigned int) block_size);
    printf("Block count: %u\n", (unsigned int) block_count);
    printf("FAT starts: %u\n", (unsigned int) fat_start);
    printf("FAT blocks: %u\n", (unsigned int) fat_block);
    printf("Root directory starts: %u\n", (unsigned int) root_dir_start);
    printf("Root directory blocks: %u\n\n", (unsigned int) root_dir_block);

    /* Print the FAT information */
    printf("FAT information\n");
    printf("Free blocks: %u\n", (unsigned int) free_block);
    printf("Reserved blocks: %u\n", (unsigned int) reserved_block);
    printf("Allocated blocks: %u\n", allocated_block);
}