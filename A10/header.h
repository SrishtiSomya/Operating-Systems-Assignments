#ifndef HEADER_H
#define HEADER_H

#include <sys/types.h>

#define NAME_LEN 23u
#define METADATA_SIZE 32u

#define BLOCK_SIZE 1024u
#define NBLOCKS 65536u

#define SUPERBLOCK 0u
#define BITMAP_START_BLOCK 1u
#define BITMAP_BLOCKS 8u
#define FAT_START_BLOCK 9u
#define FAT_BLOCKS 256u
#define ROOT_DIR_BLOCK 265u
#define FIRST_USER_BLOCK 266u
#define SB_NBLOCKS 0u
#define SB_NFREEBLOCKS 4u
#define SB_RBN 8u
#define BITMAP_START_BYTE (BITMAP_START_BLOCK * BLOCK_SIZE)
#define FAT_NULL 0u
#define FAT_START_BYTE (FAT_START_BLOCK * BLOCK_SIZE)
#define ENTRIES_PER_BLOCK (BLOCK_SIZE / METADATA_SIZE)
#define FTOK_ID '1'
#define FTOK_PATH "/"

struct metadata {
    char type;
    char name[NAME_LEN];
    unsigned int size;
    unsigned int firstblock;
};

typedef char _check_metadata_size[sizeof(struct metadata) == METADATA_SIZE ? 1 : -1];
typedef char _check_entry_count[ENTRIES_PER_BLOCK == 32u ? 1 : -1];

#endif
