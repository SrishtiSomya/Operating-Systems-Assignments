#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

const char *G = "graph.txt";
int n;
 
void findN() {
    FILE *fp = fopen(G, "r");
    if (!fp) {
        perror("File open failed");
        exit(1);
    }
    fscanf(fp, "%d", &n);
    fclose(fp);
}
 
int *visited(int argc, char *argv[]) {
    int *vis = calloc(n + 1, sizeof(int));
    for (int i = 1; i < argc; i++) {
        int x = atoi(argv[i]);
        if (x >= 0 && x <= n)
            vis[x] = 1;
    }
    return vis;
}
 
int *neighbours(int node, int *cnt) {
    FILE *fp = fopen(G, "r");
    if (!fp) return NULL;

    char line[256];
    fgets(line, sizeof(line), fp);  

    while (fgets(line, sizeof(line), fp)) {
        int u;
        if (sscanf(line, "%d", &u) != 1) continue;
        if (u != node) continue;

        char *arrow = strstr(line, "->");
        if (!arrow) break;
        arrow += 2;

        int *arr = malloc(n * sizeof(int));
        *cnt = 0;

        char *tok = strtok(arrow, " \n");
        while (tok) {
            arr[(*cnt)++] = atoi(tok);
            tok = strtok(NULL, " \n");
        }
        fclose(fp);
        return arr;
    }
    fclose(fp);
    *cnt = 0;
    return NULL;
}

int main(int argc, char *argv[]) {
    findN();

    if (argc == 1) {
        printf("*** Process %d:\n", getpid());

        pid_t pid = fork();
        if (pid == 0) {
            char *args[] = {"./a.out", "1", NULL};
            execvp(args[0], args);
            exit(1);
        }

        int status;
        waitpid(pid, &status, 0);

        if (WEXITSTATUS(status) == 0)
            printf("Hamiltonian cycle found\n");
        else
            printf("No Hamiltonian cycle found\n");

        return 0;
    }

    printf("*** Process %d: ", getpid());
    for (int i = 1; i < argc; i++)
        printf("%s ", argv[i]);
    printf("\n");

    int *vis = visited(argc, argv);
    int curr = atoi(argv[argc - 1]);

    int cnt;
    int *neigh = neighbours(curr, &cnt);
    if (!neigh) exit(1);

    if (argc == n + 1) {
        for (int i = 0; i < cnt; i++) {
            if (neigh[i] == 1) {
                printf("Hamiltonian cycle found: ");
                for (int j = 1; j < argc; j++)
                    printf("%s ", argv[j]);
                printf("%d \n", neigh[i]);
                exit(0);
            }
        }
        exit(1);
    }

    for (int i = 0; i < cnt; i++) {
        if (vis[neigh[i]]) continue;

        pid_t pid = fork();
        if (pid == 0) {
            char **args = malloc((argc + 2) * sizeof(char *));
            for (int j = 0; j < argc; j++)
                args[j] = argv[j];

            char *buf = malloc(20);
            sprintf(buf, "%d", neigh[i]);

            args[argc] = buf;
            args[argc + 1] = NULL;

            execvp(args[0], args);
            exit(1);
        }

        int status;
        waitpid(pid, &status, 0);

        if (WEXITSTATUS(status) == 0)
            exit(0);
    }

    exit(1);
}
