#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#include "header.h"

unsigned char *diskData;
int totalBlocks;
int freeBlocks;
int rootBlock;

int readMetadataEntry(unsigned int firstBn, unsigned int index, struct metadata *out);

int findEntryByName(unsigned int dirBn, char *name, unsigned int startIndex,
                       struct metadata *outEntry, unsigned int *outIndex)
{
    struct metadata dirDot;
    readMetadataEntry(dirBn, 0, &dirDot);

    int i;
    for (i = startIndex; i < (int)dirDot.size; i++) {
        struct metadata entry;
        readMetadataEntry(dirBn, i, &entry);
        if (strcmp(entry.name, name) == 0) {
            if (outEntry) {
                *outEntry = entry;
            }
            if (outIndex) {
                *outIndex = i;
            }
            return 1;
        }
    }

    return 0;
}

int parseParentAndName(char *path, char *parentOut, int parentOutSz,
                          char *nameOut, int nameOutSz)
{
    char *slash = strrchr(path, '/');

    if (!slash) {
        snprintf(parentOut, (size_t)parentOutSz, ".");
        snprintf(nameOut, (size_t)nameOutSz, "%s", path);
        return 1;
    }

    if (slash == path) {
        snprintf(parentOut, (size_t)parentOutSz, "/");
        snprintf(nameOut, (size_t)nameOutSz, "%s", slash + 1);
        return 1;
    }

    int parentLen = (int)(slash - path);
    if (parentLen >= parentOutSz) {
        parentLen = parentOutSz - 1;
    }
    memcpy(parentOut, path, (size_t)parentLen);
    parentOut[parentLen] = '\0';
    snprintf(nameOut, (size_t)nameOutSz, "%s", slash + 1);
    return 1;
}

int findFileSizeInParent(unsigned int parentBn, char *baseName, unsigned int *outSize)
{
    struct metadata entry;
    if (!findEntryByName(parentBn, baseName, 0, &entry, NULL)) {
        return 0;
    }
    *outSize = entry.size;
    return 1;
}

unsigned int readUInt(unsigned int p)
{
    unsigned int val;
    memcpy(&val, diskData + p, 4);
    return val;
}

void writeUInt(unsigned int p, unsigned int val)
{
    memcpy(diskData + p, &val, 4);
}

unsigned int fatGetNext(unsigned int b)
{
    unsigned int off = FAT_START_BYTE + b * 4u;
    return readUInt(off);
}

void fatSetNext(unsigned int b, unsigned int next)
{
    unsigned int off = FAT_START_BYTE + b * 4u;
    writeUInt(off, next);
}

int isBlockFree(unsigned int b)
{
    unsigned int byteOff = BITMAP_START_BYTE + b / 8;
    unsigned int bitPos = 7 - (b % 8);
    return (diskData[byteOff] >> bitPos) & 1u ? 0 : 1;
}

void setBlockUsed(unsigned int b, int val)
{
    unsigned int byteOff = BITMAP_START_BYTE + b / 8;
    unsigned int bitPos = 7 - (b % 8);
    if (val) {
        diskData[byteOff] |= (unsigned char)(1u << bitPos);
    } else {
        diskData[byteOff] &= (unsigned char)~(1u << bitPos);
    }
}

void joinDisk(void)
{
    key_t key = ftok(FTOK_PATH, FTOK_ID);
    if (key == (key_t)-1) {
        perror("ftok");
        exit(1);
    }

    int shmid = shmget(key, 0, 0666);
    if (shmid < 0) {
        perror("shmget: virtual disk not found - run diskmanager c first");
        exit(1);
    }

    diskData = (unsigned char *)shmat(shmid, NULL, 0);
    if (diskData == (unsigned char *)-1) {
        perror("shmat");
        exit(1);
    }

    totalBlocks = readUInt(SB_NBLOCKS);
    freeBlocks = readUInt(SB_NFREEBLOCKS);
    rootBlock = readUInt(SB_RBN);
    // printf("blocks %d free %d root %d\n", totalBlocks, freeBlocks, rootBlock);

    srand((unsigned int)time(NULL));
}

void leaveDisk(void)
{
    if (diskData && diskData != (unsigned char *)-1) {
        shmdt(diskData);
    }
    diskData = NULL;
}

unsigned int getFreeBlock(void)
{
    freeBlocks = readUInt(SB_NFREEBLOCKS);
    if (freeBlocks == 0) {
        printf("*** Error: disk full\n");
        exit(1);
    }

    unsigned int b;
    // random pick is okay here, even if it loops a bit 
    do {
        b = FIRST_USER_BLOCK + (unsigned int)rand() % (totalBlocks - FIRST_USER_BLOCK);
    } while (!isBlockFree(b));

    setBlockUsed(b, 1);
    freeBlocks = readUInt(SB_NFREEBLOCKS) - 1;
    writeUInt(SB_NFREEBLOCKS, freeBlocks);
    // printf("allocated %u freeNow %d\n", b, freeBlocks);

    memset(diskData + b * BLOCK_SIZE, 0, BLOCK_SIZE);
    return b;
}

void freeBlock(unsigned int b)
{
    setBlockUsed(b, 0);
    fatSetNext(b, FAT_NULL);
    freeBlocks = readUInt(SB_NFREEBLOCKS) + 1;
    writeUInt(SB_NFREEBLOCKS, freeBlocks);
}

int readMetadataEntry(unsigned int firstBn, unsigned int index, struct metadata *out)
{
    unsigned int block = firstBn;
    unsigned int entriesSeen = 0;

    while (block != FAT_NULL) {
        unsigned int entriesInBlock = ENTRIES_PER_BLOCK;
        int i;
        for (i = 0; i < (int)entriesInBlock; i++) {
            if (entriesSeen == index) {
                unsigned int off = block * BLOCK_SIZE + i * METADATA_SIZE;
                memcpy(out, diskData + off, sizeof(struct metadata));
                return 1;
            }
            entriesSeen++;
        }
        block = fatGetNext(block);
    }
    return 0;
}

int writeMetadataEntry(unsigned int firstBn, unsigned int index, struct metadata *m)
{
    unsigned int block = firstBn;
    unsigned int entriesSeen = 0;

    while (block != FAT_NULL) {
        unsigned int entriesInBlock = ENTRIES_PER_BLOCK;
        int i;
        for (i = 0; i < (int)entriesInBlock; i++) {
            if (entriesSeen == index) {
                unsigned int off = block * BLOCK_SIZE + i * METADATA_SIZE;
                memcpy(diskData + off, m, sizeof(struct metadata));
                return 1;
            }
            entriesSeen++;
        }
        block = fatGetNext(block);
    }
    return 0;
}

unsigned int countChainSlots(unsigned int firstBn)
{
    unsigned int count = 0;
    unsigned int block = firstBn;
    while (block != FAT_NULL) {
        count += ENTRIES_PER_BLOCK;
        block = fatGetNext(block);
    }
    return count;
}

unsigned int extendBlockChain(unsigned int firstBn)
{
    unsigned int block = firstBn;
    while (fatGetNext(block) != FAT_NULL) {
        block = fatGetNext(block);
    }

    unsigned int newBlock = getFreeBlock();
    fatSetNext(block, newBlock);
    fatSetNext(newBlock, FAT_NULL);
    return newBlock;
}

unsigned int resolvePath(unsigned int startBn, char *path, char *outType, unsigned int *parentBn, char *baseName)
{
    if (!path || path[0] == '\0')
        return 0;

    char buf[4096];
    strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    unsigned int curBn;
    if (buf[0] == '/')
        curBn = rootBlock;
    else
        curBn = startBn;

    int len = (int)strlen(buf);
    while (len > 1 && buf[len - 1] == '/')
        buf[--len] = '\0';

    if (strcmp(buf, "/") == 0) {
        if (outType)
            *outType = 'd';
        if (parentBn)
            *parentBn = rootBlock;
        if (baseName)
            strcpy(baseName, "/");
        return rootBlock;
    }

    char *token;
    char *rest = buf;
    if (buf[0] == '/')
        rest++;

    unsigned int prevBn = curBn;

    char *parts[512];
    int count = 0;
    char tmp[4096];
    strncpy(tmp, rest, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';

    token = strtok(tmp, "/");
    while (token) {
        parts[count++] = token;
        token = strtok(NULL, "/");
    }

    if (count == 0) {
        if (outType)
            *outType = 'd';
        if (parentBn)
            *parentBn = curBn;
        if (baseName)
            strcpy(baseName, ".");
        return curBn;
    }

    int i;
    for (i = 0; i < count; i++) {
        char *comp = parts[i];
        int isLast = (i == count - 1);

        if (strcmp(comp, ".") == 0) {
            if (isLast) {
                if (outType)
                    *outType = 'd';
                if (parentBn)
                    *parentBn = prevBn;
                if (baseName)
                    strcpy(baseName, ".");
                return curBn;
            }
            continue;
        }

        if (strcmp(comp, "..") == 0) {
            struct metadata m;
            if (!readMetadataEntry(curBn, 1, &m)) {
                return 0;
            }
            prevBn = curBn;
            curBn = m.firstblock;
            if (isLast) {
                if (outType)
                    *outType = 'd';
                if (parentBn)
                    *parentBn = prevBn;
                if (baseName)
                    strcpy(baseName, "..");
                return curBn;
            }
            continue;
        }

        struct metadata dot;
        if (!readMetadataEntry(curBn, 0, &dot)) {
            return 0;
        }
        unsigned int dirSize = dot.size;
        int idx;
        int found = 0;
        struct metadata foundM;
        for (idx = 2; idx < (int)dirSize; idx++) {
            struct metadata m;
            if (!readMetadataEntry(curBn, idx, &m)) {
                break;
            }
            if (strcmp(m.name, comp) == 0) {
                foundM = m;
                found = 1;
                break;
            }
        }

        if (!found) {
            return 0;
        }

        if (isLast) {
            if (outType)
                *outType = foundM.type;
            if (parentBn)
                *parentBn = curBn;
            if (baseName)
                strncpy(baseName, comp, NAME_LEN - 1);
            return foundM.firstblock;
        }

        if (foundM.type != 'd') {
            return 0;
        }
        prevBn = curBn;
        curBn = foundM.firstblock;
    }

    if (outType)
        *outType = 'd';
    if (parentBn)
        *parentBn = prevBn;
    if (baseName)
        strcpy(baseName, ".");
    return curBn;
}

unsigned int resolvePathToBlock(unsigned int cwdBn, char *path)
{
    return resolvePath(cwdBn, path, NULL, NULL, NULL);
}

int addDirectoryEntry(unsigned int dirBn, struct metadata *m)
{
    struct metadata dot;
    readMetadataEntry(dirBn, 0, &dot);
    unsigned int dirSize = dot.size;

    unsigned int slots = countChainSlots(dirBn);
    if (dirSize >= slots) {
        extendBlockChain(dirBn);
    }

    if (!writeMetadataEntry(dirBn, dirSize, m)) {
        return 0;
    }

    dot.size = dirSize + 1;
    writeMetadataEntry(dirBn, 0, &dot);

    return 1;
}

int vdMakeDir(unsigned int cwdBn, char *path)
{
    if (!path || path[0] == '\0') {
        printf("*** Error: md requires a directory name\n");
        return 0;
    }

    char pathbuf[4096];
    strncpy(pathbuf, path, sizeof(pathbuf) - 1);
    pathbuf[sizeof(pathbuf) - 1] = '\0';

    int plen = (int)strlen(pathbuf);
    while (plen > 1 && pathbuf[plen - 1] == '/')
        pathbuf[--plen] = '\0';

    char parentPath[4096];
    char newname[NAME_LEN];

    parseParentAndName(pathbuf, parentPath, sizeof(parentPath), newname, sizeof(newname));
    newname[NAME_LEN - 1] = '\0';

    if (strlen(newname) == 0) {
        printf("*** Error: invalid directory name\n");
        return 0;
    }

    unsigned int parentBn = resolvePathToBlock(cwdBn, parentPath);
    if (parentBn == 0) {
        printf("*** Error: parent directory not found: %s\n", parentPath);
        return 0;
    }
    // printf("mkdir parent %u name %s\n", parentBn, newname);

    struct metadata parentDot;
    readMetadataEntry(parentBn, 0, &parentDot);
    if (parentDot.type != 'd') {
        printf("*** Error: %s is not a directory\n", parentPath);
        return 0;
    }

    if (findEntryByName(parentBn, newname, 2, NULL, NULL)) {
        printf("*** Error: %s already exists\n", newname);
        return 0;
    }

    unsigned int newBn = getFreeBlock();

    struct metadata dot, dotdot;

    dot.type = 'd';
    memset(dot.name, 0, NAME_LEN);
    strncpy(dot.name, ".", NAME_LEN - 1);
    dot.size = 2;
    dot.firstblock = newBn;

    dotdot.type = 'd';
    memset(dotdot.name, 0, NAME_LEN);
    strncpy(dotdot.name, "..", NAME_LEN - 1);
    dotdot.size = 0;
    dotdot.firstblock = parentBn;

    memcpy(diskData + newBn * BLOCK_SIZE, &dot, sizeof(struct metadata));
    memcpy(diskData + newBn * BLOCK_SIZE + sizeof(struct metadata), &dotdot, sizeof(struct metadata));

    struct metadata entry;
    entry.type = 'd';
    memset(entry.name, 0, NAME_LEN);
    snprintf(entry.name, NAME_LEN, "%s", newname);
    entry.size = 0;
    entry.firstblock = newBn;

    addDirectoryEntry(parentBn, &entry);

    return 1;
}

void vdList(unsigned int cwdBn, char *path)
{
    unsigned int targetBn;
    char type = 'd';

    if (!path || path[0] == '\0') {
        targetBn = cwdBn;
    } else {
        unsigned int pbn;
        char bname[NAME_LEN];
        targetBn = resolvePath(cwdBn, path, &type, &pbn, bname);
        if (targetBn == 0) {
            printf("*** Error: %s not found\n", path);
            return;
        }
    }

    if (type == 'f') {
        char bname[NAME_LEN];
        unsigned int pbn;
        char t;
        unsigned int fbn = resolvePath(cwdBn, path, &t, &pbn, bname);
        if (fbn == 0) {
            printf("*** Error: not found\n");
            return;
        }

        struct metadata pdot;
        readMetadataEntry(pbn, 0, &pdot);
        struct metadata file_meta;
        if (findEntryByName(pbn, bname, 0, &file_meta, NULL)) {
            printf("%-8u %c %-8u %s\n", fbn, file_meta.type, file_meta.size, path);
            return;
        }
        return;
    }

    struct metadata dot;
    readMetadataEntry(targetBn, 0, &dot);
    unsigned int dirSize = dot.size;

    printf("Total %u entries\n", dirSize);
    printf("-----------------------------------------------------------------------\n");
    printf("TYPE  %-23s %6s  %s\n", "NAME", "SIZE", "FIRST BLOCK");
    printf("-----------------------------------------------------------------------\n");

    int i;
    for (i = 0; i < (int)dirSize; i++) {
        struct metadata m;
        readMetadataEntry(targetBn, i, &m);
        char displayName[NAME_LEN + 2];
        unsigned int displaySize = m.size;
        if (m.type == 'd') {
            snprintf(displayName, sizeof(displayName), "%s/", m.name);
            if (strcmp(m.name, ".") != 0) {
                struct metadata subdot;
                if (readMetadataEntry(m.firstblock, 0, &subdot))
                    displaySize = subdot.size;
            }
        } else {
            strncpy(displayName, m.name, NAME_LEN);
            displayName[NAME_LEN] = '\0';
        }
        printf("  %c   %-23s %6u  %u\n", m.type, displayName, displaySize, m.firstblock);
    }
    printf("-----------------------------------------------------------------------\n");
}

void vdListNames(unsigned int cwdBn)
{
    struct metadata dot;
    readMetadataEntry(cwdBn, 0, &dot);
    unsigned int dirSize = dot.size;

    int i;
    int col = 0;
    for (i = 0; i < (int)dirSize; i++) {
        struct metadata m;
        readMetadataEntry(cwdBn, i, &m);
        char displayName[NAME_LEN + 2];
        if (m.type == 'd') {
            snprintf(displayName, sizeof(displayName), "%s/", m.name);
        } else {
            strncpy(displayName, m.name, NAME_LEN);
            displayName[NAME_LEN] = '\0';
        }

        printf(" %-14s", displayName);
        col++;
        if (col % 4 == 0) {
            printf("\n");
        }
    }
    if (col % 4 != 0) {
        printf("\n");
    }
}

unsigned int writeFileBlocks(unsigned char *buf, unsigned int size)
{
    if (size == 0) {
        unsigned int b = getFreeBlock();
        fatSetNext(b, FAT_NULL);
        return b;
    }

    unsigned int firstBn = getFreeBlock();
    unsigned int curBn = firstBn;
    unsigned int written = 0;

    while (written < size) {
        unsigned int chunk = size - written;
        if (chunk > BLOCK_SIZE) {
            chunk = BLOCK_SIZE;
        }
        memcpy(diskData + curBn * BLOCK_SIZE, buf + written, chunk);
        written += chunk;
        if (written < size) {
            unsigned int nextBn = getFreeBlock();
            fatSetNext(curBn, nextBn);
            curBn = nextBn;
        } else {
            fatSetNext(curBn, FAT_NULL);
        }
    }
    return firstBn;
}

void freeBlockChain(unsigned int bn)
{
    while (bn != FAT_NULL) {
        unsigned int next = fatGetNext(bn);
        freeBlock(bn);
        bn = next;
    }
}

void storeVdFile(unsigned int dirBn, char *fname, unsigned char *buf, unsigned int size)
{
    struct metadata dirDot;
    readMetadataEntry(dirBn, 0, &dirDot);
    unsigned int dirSize = dirDot.size;

    unsigned int i;
    for (i = 2; i < dirSize; i++) {
        struct metadata m;
        readMetadataEntry(dirBn, i, &m);
        if (strcmp(m.name, fname) == 0 && m.type == 'f') {
            freeBlockChain(m.firstblock);
            m.firstblock = writeFileBlocks(buf, size);
            m.size = size;
            writeMetadataEntry(dirBn, i, &m);
            return;
        }
    }

    unsigned int firstBn = writeFileBlocks(buf, size);

    struct metadata entry;
    entry.type = 'f';
    memset(entry.name, 0, NAME_LEN);
    strncpy(entry.name, fname, NAME_LEN - 1);
    entry.size = size;
    entry.firstblock = firstBn;

    addDirectoryEntry(dirBn, &entry);
}

unsigned char *readVdFile(unsigned int firstBn, unsigned int size)
{
    unsigned char *buf = (unsigned char *)malloc(size + 1);
    if (!buf) {
        perror("malloc");
        exit(1);
    }

    unsigned int readSoFar = 0;
    unsigned int block = firstBn;
    while (block != FAT_NULL && readSoFar < size) {
        unsigned int chunk = size - readSoFar;
        if (chunk > BLOCK_SIZE) {
            chunk = BLOCK_SIZE;
        }
        memcpy(buf + readSoFar, diskData + block * BLOCK_SIZE, chunk);
        readSoFar += chunk;
        block = fatGetNext(block);
    }
    buf[size] = '\0';
    return buf;
}

void copyFile(unsigned int cwdBn, char *src, char *dst)
{
    int srcIsHd = (src[0] == '`');
    int dstIsHd = (dst[0] == '`');

    char *srcPath = srcIsHd ? src + 1 : src;
    char *dstPath = dstIsHd ? dst + 1 : dst;
    // printf("cp %s %s\n", srcPath, dstPath);
    // printf("flags %d %d\n", srcIsHd, dstIsHd);

    if (srcIsHd && !dstIsHd) {
        // copy from host to virtual disk
        FILE *fp = fopen(srcPath, "rb");
        if (!fp) {
            printf("*** Error: Unable to read input file %s\n", srcPath);
            return;
        }
        fseek(fp, 0, SEEK_END);
        long fsize = ftell(fp);
        // printf("host size %ld\n", fsize);
        rewind(fp);
        unsigned char *buf = (unsigned char *)malloc(fsize + 1);
        if (!buf) {
            perror("malloc");
            fclose(fp);
            return;
        }
        int rd = (int)fread(buf, 1, (size_t)fsize, fp);
        (void)rd;
        fclose(fp);

        char *bname = strrchr(srcPath, '/');
        bname = bname ? bname + 1 : srcPath;

        unsigned int destDirBn;
        char destFname[NAME_LEN];

        char type;
        unsigned int pbn;
        char last[NAME_LEN];
        unsigned int destBn = resolvePath(cwdBn, dstPath, &type, &pbn, last);

        if (destBn != 0 && type == 'd') {
            destDirBn = destBn;
            strncpy(destFname, bname, NAME_LEN - 1);
            destFname[NAME_LEN - 1] = '\0';
        } else {
            char parentPathBuf[4096];
            char fnameBuf[NAME_LEN];

            parseParentAndName(dstPath, parentPathBuf, sizeof(parentPathBuf), fnameBuf, sizeof(fnameBuf));
            fnameBuf[NAME_LEN - 1] = '\0';

            destDirBn = resolvePathToBlock(cwdBn, parentPathBuf);
            if (destDirBn == 0) {
                printf("*** Error: destination directory not found\n");
                free(buf);
                return;
            }
            strncpy(destFname, fnameBuf, NAME_LEN - 1);
            destFname[NAME_LEN - 1] = '\0';
        }

        storeVdFile(destDirBn, destFname, buf, (unsigned int)fsize);
        free(buf);
        return;
    }

    if (!srcIsHd && dstIsHd) {
        // copy from virtual disk to host
        char type;
        unsigned int pbn;
        char last[NAME_LEN];
        unsigned int srcBn = resolvePath(cwdBn, srcPath, &type, &pbn, last);
        if (srcBn == 0 || type != 'f') {
            printf("*** Error: VD source file not found: %s\n", srcPath);
            return;
        }

        struct metadata pdot;
        readMetadataEntry(pbn, 0, &pdot);
        unsigned int srcSize = 0;

        (void)pdot;
        if (!findFileSizeInParent(pbn, last, &srcSize)) {
            printf("*** Error: VD source file metadata not found: %s\n", srcPath);
            return;
        }

        unsigned char *buf = readVdFile(srcBn, srcSize);

        FILE *fp = fopen(dstPath, "wb");
        if (!fp) {
            printf("*** Error: cannot open HD destination %s\n", dstPath);
            free(buf);
            return;
        }
        fwrite(buf, 1, srcSize, fp);
        fclose(fp);
        free(buf);
        return;
    }

    if (!srcIsHd && !dstIsHd) {
        // virtual disk to virtual disk
        char type;
        unsigned int pbn;
        char last[NAME_LEN];
        unsigned int srcBn = resolvePath(cwdBn, srcPath, &type, &pbn, last);
        if (srcBn == 0 || type != 'f') {
            printf("*** Error: VD source file not found: %s\n", srcPath);
            return;
        }

        struct metadata pdot;
        readMetadataEntry(pbn, 0, &pdot);
        unsigned int srcSize = 0;
        char *srcBname = strrchr(srcPath, '/');
        srcBname = srcBname ? srcBname + 1 : srcPath;

        (void)pdot;
        if (!findFileSizeInParent(pbn, last, &srcSize)) {
            printf("*** Error: VD source file metadata not found: %s\n", srcPath);
            return;
        }

        unsigned char *buf = readVdFile(srcBn, srcSize);

        unsigned int destDirBn;
        char destFname[NAME_LEN];

        char dtype;
        unsigned int dpbn;
        char dlast[NAME_LEN];
        unsigned int dstBn = resolvePath(cwdBn, dstPath, &dtype, &dpbn, dlast);

        if (dstBn != 0 && dtype == 'd') {
            destDirBn = dstBn;
            strncpy(destFname, srcBname, NAME_LEN - 1);
            destFname[NAME_LEN - 1] = '\0';
        } else {
            char parentBuf[4096];
            char fnameBuf[NAME_LEN];

            parseParentAndName(dstPath, parentBuf, sizeof(parentBuf), fnameBuf, sizeof(fnameBuf));
            fnameBuf[NAME_LEN - 1] = '\0';

            destDirBn = resolvePathToBlock(cwdBn, parentBuf);
            if (destDirBn == 0) {
                printf("*** Error: destination directory not found\n");
                free(buf);
                return;
            }
            strncpy(destFname, fnameBuf, NAME_LEN - 1);
            destFname[NAME_LEN - 1] = '\0';
        }
        // printf("dst dir %u dst name %s\n", destDirBn, destFname);

        storeVdFile(destDirBn, destFname, buf, srcSize);
        free(buf);
        return;
    }

    printf("*** Error: cp does not support HD to HD copies\n");
}

void printVdFile(unsigned int cwdBn, char *path)
{
    char type;
    unsigned int pbn;
    char last[NAME_LEN];
    unsigned int fbn = resolvePath(cwdBn, path, &type, &pbn, last);

    if (fbn == 0 || type != 'f') {
        printf("*** Error: file not found: %s\n", path);
        return;
    }

    struct metadata pdot;
    readMetadataEntry(pbn, 0, &pdot);
    unsigned int fsize = 0;

    if (!findFileSizeInParent(pbn, last, &fsize)) {
        printf("*** Error: unable to read metadata for %s\n", path);
        return;
    }

    unsigned char *buf = readVdFile(fbn, fsize);
    fwrite(buf, 1, fsize, stdout);
    if (fsize > 0 && buf[fsize - 1] != '\n') {
        printf("\n");
    }
    free(buf);
}
