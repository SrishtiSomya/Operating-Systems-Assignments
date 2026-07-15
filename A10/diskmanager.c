#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <errno.h>

#include "header.h"

void setBitmapEntry(unsigned char *virtualDisk, int bitIndex, int val)
{
    int bytePos = BITMAP_START_BYTE + (bitIndex / 8);
    int bitPos = 7 - (bitIndex % 8);

    if (val) {
        virtualDisk[bytePos] |= (1u << bitPos);
    } else {
        virtualDisk[bytePos] &= ~(1u << bitPos);
    }
}

void writeUInt(unsigned char *virtualDisk, int p, int val)
{
    memcpy(virtualDisk + p, &val, 4);
}

void initializeSuperblock(unsigned char *virtualDisk)
{
    int total = NBLOCKS;
    int freeNow = NBLOCKS - FIRST_USER_BLOCK;
    int root = ROOT_DIR_BLOCK;

    writeUInt(virtualDisk, 0, total);
    writeUInt(virtualDisk, 4, freeNow);
    writeUInt(virtualDisk, 8, root);
}

void initializeBitmap(unsigned char *virtualDisk)
{
    memset(virtualDisk + BLOCK_SIZE, 0, BITMAP_BLOCKS * BLOCK_SIZE);

    int i;
    for (i = 0; i < (int)FIRST_USER_BLOCK; i++) {
        // reserve metadata area first
        setBitmapEntry(virtualDisk, i, 1);
    }
}

void initializeFat(unsigned char *virtualDisk)
{
    memset(virtualDisk + FAT_START_BLOCK * BLOCK_SIZE, 0, FAT_BLOCKS * BLOCK_SIZE);
}

void writeMetadataBlock(unsigned char *virtualDisk, int p, struct metadata *m)
{
    memcpy(virtualDisk + p, m, sizeof(struct metadata));
}

void initializeRootDirectory(unsigned char *virtualDisk)
{
    memset(virtualDisk + ROOT_DIR_BLOCK * BLOCK_SIZE, 0, BLOCK_SIZE);

    struct metadata dot, dotdot;

    dot.type = 'd';
    memset(dot.name, 0, NAME_LEN);
    strncpy(dot.name, ".", NAME_LEN - 1);
    dot.size = 2;
    dot.firstblock = ROOT_DIR_BLOCK;

    dotdot.type = 'd';
    memset(dotdot.name, 0, NAME_LEN);
    strncpy(dotdot.name, "..", NAME_LEN - 1);
    dotdot.size = 0;
    dotdot.firstblock = ROOT_DIR_BLOCK;

    int base = ROOT_DIR_BLOCK * BLOCK_SIZE;
    writeMetadataBlock(virtualDisk, base, &dot);
    writeMetadataBlock(virtualDisk, base + sizeof(struct metadata), &dotdot);
}

void createVirtualDisk(void)
{
    key_t key = ftok(FTOK_PATH, FTOK_ID);
    if (key == (key_t)-1) {
        perror("ftok");
        exit(1);
    }
    // printf("key %d\n", (int)key);

    int shmid = shmget(key, (size_t)NBLOCKS * BLOCK_SIZE, IPC_CREAT | IPC_EXCL | 0666);
    if (shmid < 0) {
        if (errno == EEXIST) {
            printf("Virtual disk already exists. Remove it first.\n");
        } else {
            perror("shmget");
        }
        exit(1);
    }

    unsigned char *disk = (unsigned char *)shmat(shmid, NULL, 0);
    if (disk == (unsigned char *)-1) {
        perror("shmat");
        exit(1);
    }
    // printf("shmid %d\n", shmid);
    // printf("disk ptr %p\n", (void *)disk);

    memset(disk, 0, (size_t)NBLOCKS * BLOCK_SIZE);
    // printf("init start\n");
    initializeSuperblock(disk);
    initializeBitmap(disk);
    initializeFat(disk);
    initializeRootDirectory(disk);

    shmdt(disk);

    printf("+++ Virtual disk created (shmid = %d)\n", shmid);
    printf("+++ Number of blocks     = %u\n", NBLOCKS);
    printf("+++ Number of free blocks= %u\n", NBLOCKS - FIRST_USER_BLOCK);
    printf("+++ Root directory block = %u\n", ROOT_DIR_BLOCK);
}

void removeVirtualDisk(void)
{
    key_t key = ftok(FTOK_PATH, FTOK_ID);
    if (key == (key_t)-1) {
        perror("ftok");
        exit(1);
    }

    int shmid = shmget(key, 0, 0666);
    if (shmid < 0) {
        perror("shmget");
        exit(1);
    }

    if (shmctl(shmid, IPC_RMID, NULL) < 0) {
        perror("shmctl");
        exit(1);
    }

    printf("+++ Virtual disk removed.\n");
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("Usage: %s c|r\n", argv[0]);
        printf("  c  -- create and initialize the virtual disk\n");
        printf("  r  -- remove the virtual disk\n");
        exit(1);
    }

    if (argv[1][0] == 'c') {
        createVirtualDisk();
    } else if (argv[1][0] == 'r') {
        removeVirtualDisk();
    } else {
        printf("Unknown mode '%s'. Use 'c' or 'r'.\n", argv[1]);
        exit(1);
    }

    return 0;
}
