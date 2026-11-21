#include <stdio.h>
#include <stdlib.h>

unsigned char superblock[512];

int main(int argc, char *argv[]) {

    if(argc != 2) {
        printf("Too many arguments!\n");
        exit(1);
    }

    FILE *disk = fopen(argv[1], "rb");

    if(disk == NULL) {
        perror("fopen");
        exit(1);
    }

    if(fread(superblock, 1, 512, disk) != 512) {
        perror("fread");
        fclose(disk);
        exit(1);
    }

    u_int16_t block_size = ((u_int16_t) superblock[8] << 8) | superblock[9];

    printf("Super block information\n");
    printf("Block size: %u\n", (unsigned int)block_size);

    u_int32_t block_count = ((u_int32_t) superblock[10] << 24) |
                            ((uint32_t) superblock[11] << 16) |
                            ((uint32_t) superblock[12] << 8) |
                            superblock[13];
    
    printf("Block count: %u\n", (unsigned int)block_count);
    return 0;
}