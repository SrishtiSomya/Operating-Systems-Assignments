#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "header.h"
#include "diskutils.c"

#define INPUT_BUFSZ 4096
#define MAX_ARGS 256

int cwdBlock;
char cwdPath[INPUT_BUFSZ];

void shellCd(char *path)
{
    char tempPath[INPUT_BUFSZ];

    if (!path || path[0] == '\0' || strcmp(path, "/") == 0) {
        cwdBlock = rootBlock;
        cwdPath[0] = '\0';
        return;
    }

    snprintf(tempPath, sizeof(tempPath), "%s", path);
    // printf("path %s\n", tempPath);
    int n = (int)strlen(tempPath);
    while (n > 1 && tempPath[n - 1] == '/')
        tempPath[--n] = '\0';

    char type;
    unsigned int parent;
    char base[NAME_LEN];
    unsigned int target = resolvePath(cwdBlock, tempPath, &type, &parent, base);

    if (target == 0 || type != 'd') {
        printf("*** Error: unable to change to directory %s\n", path);
        return;
    }

    cwdBlock = target;

    if (tempPath[0] == '/') {
        char rebuilt[INPUT_BUFSZ];
        rebuilt[0] = '\0';

        char copy1[INPUT_BUFSZ];
        snprintf(copy1, sizeof(copy1), "%s", tempPath);
        char *token = strtok(copy1 + 1, "/");
        while (token) {
            if (strcmp(token, "..") == 0) {
                char *lastSl = strrchr(rebuilt, '/');
                if (lastSl)
                    *lastSl = '\0';
                else
                    rebuilt[0] = '\0';
            } else if (strcmp(token, ".") != 0) {
                // keeping this simple for now, no fancy path stack
                strncat(rebuilt, "/", sizeof(rebuilt) - strlen(rebuilt) - 1);
                strncat(rebuilt, token, sizeof(rebuilt) - strlen(rebuilt) - 1);
            }
            token = strtok(NULL, "/");
        }
        snprintf(cwdPath, sizeof(cwdPath), "%s", rebuilt);
    } else {
        char copy2[INPUT_BUFSZ];
        snprintf(copy2, sizeof(copy2), "%s", tempPath);
        char *token = strtok(copy2, "/");
        while (token) {
            if (strcmp(token, "..") == 0) {
                char *lastSl = strrchr(cwdPath, '/');
                if (lastSl)
                    *lastSl = '\0';
                else
                    cwdPath[0] = '\0';
            } else if (strcmp(token, ".") != 0) {
                strncat(cwdPath, "/", sizeof(cwdPath) - strlen(cwdPath) - 1);
                strncat(cwdPath, token, sizeof(cwdPath) - strlen(cwdPath) - 1);
            }
            token = strtok(NULL, "/");
        }
    }
}

int splitArgs(char *line, char *argv[], int maxArgs)
{
    int count = 0;
    char *p = line;

    while (*p) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (!*p)
            break;

        argv[count++] = p;
        if (count >= maxArgs)
            break;

        while (*p && *p != ' ' && *p != '\t')
            p++;
        if (*p) {
            *p = '\0';
            p++;
        }
    }
    return count;
}

int main(void)
{
    joinDisk();

    printf("+++ Number of blocks = %u\n", totalBlocks);
    printf("+++ Number of free blocks = %u\n", freeBlocks);
    printf("+++ First block of the root directory = %u\n", rootBlock);

    cwdBlock = rootBlock;
    cwdPath[0] = '\0';

    char line[INPUT_BUFSZ];
    char *args[MAX_ARGS];

    while (1) {
        printf("[foosh] VD:%s> ", cwdPath);
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
            break;

        int lineLen = (int)strlen(line);
        if (lineLen > 0 && line[lineLen - 1] == '\n')
            line[--lineLen] = '\0';
        if (lineLen > 0 && line[lineLen - 1] == '\r')
            line[--lineLen] = '\0';

        int count = splitArgs(line, args, MAX_ARGS);
        if (count == 0)
            continue;
        // printf("count %d\n", count);

        char *cmd = args[0];
        // printf("cmd %s\n", cmd);

        if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) {
            freeBlocks = readUInt(SB_NFREEBLOCKS);
            printf("+++ Number of free blocks = %u\n", freeBlocks);
            break;
        }

        if (strcmp(cmd, "md") == 0 || strcmp(cmd, "mkdir") == 0) {
            if (count < 2)
                printf("*** Error: usage: md <dirname>\n");
            else
                vdMakeDir(cwdBlock, args[1]);
            continue;
        }

        if (strcmp(cmd, "cd") == 0 || strcmp(cmd, "chdir") == 0) {
            if (count < 2)
                shellCd(NULL);
            else
                shellCd(args[1]);
            // printf("cwd %s\n", cwdPath);
            continue;
        }

        if (strcmp(cmd, "dir") == 0) {
            vdListNames(cwdBlock);
            continue;
        }

        if (strcmp(cmd, "ls") == 0) {
            if (count < 2)
                vdList(cwdBlock, NULL);
            else
                vdList(cwdBlock, args[1]);
            continue;
        }

        if (strcmp(cmd, "cp") == 0 || strcmp(cmd, "copy") == 0) {
            if (count < 3)
                printf("*** Error: usage: cp <src> <dst>\n");
            else
                copyFile(cwdBlock, args[1], args[2]);
            continue;
        }

        if (strcmp(cmd, "prn") == 0 || strcmp(cmd, "type") == 0) {
            if (count < 2)
                printf("*** Error: usage: prn <file>\n");
            else
                printVdFile(cwdBlock, args[1]);
            continue;
        }

        printf("*** Error: unknown command '%s'\n", cmd);
    }

    leaveDisk();
    return 0;
}
