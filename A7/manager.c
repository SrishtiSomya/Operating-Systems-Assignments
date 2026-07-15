#define _XOPEN_SOURCE 700
#include <pthread.h>
#include <stdio.h>
#include <fcntl.h>  //It is used for flags here O_READONLY
#include <unistd.h> //Unix Standard
#include "global.h"
#include <stdlib.h>
#include <string.h> //for memset

extern void *worker(void *arg);

void init_status()
{
    for (int i = 0; i < MAXPARTS; i++)
    {
        PSTAT[i] = PENDING;
    }
    for (int i = 0; i < MAXWORKERS; i++)
    {
        WSTAT[i] = START;
        WINFO[i] = -1;
    }
    memset(line, 0, sizeof(line));
    return;
}

void init_bookkeep()
{
    memset(NPARTS, 0, sizeof(NPARTS));
    memset(NWORKERS, 0, sizeof(NWORKERS));
    memset(D, 0, sizeof(D));
    memset(nD, 0, sizeof(nD));
    memset(P, 0, sizeof(P));
    memset(nP, 0, sizeof(nP));
    memset(todo, 0, sizeof(todo));
    memset(ntodo, 0, sizeof(ntodo));
    return;
}

void printbookkeep(int idx)
{
    printf("No of Parts: %d\nNo of Workers: %d\n\n", NPARTS[idx], NWORKERS[idx]);
    printf("Dependencies\n");
    for (int i = 0; i < NPARTS[idx]; i++)
    {
        printf("%d -> ", i);
        for (int j = 0; j < nD[i][idx]; j++)
        {
            printf("%d ", D[i][j][idx]);
        }
        printf("\n");
    }
    printf("\n");
    printf("Prereuisites\n");
    for (int i = 0; i < NPARTS[idx]; i++)
    {
        printf("%d <- ", i);
        for (int j = 0; j < nP[i][idx]; j++)
        {
            printf("%d ", P[i][j][idx]);
        }
        printf("\n");
    }
    printf("\n");
    printf("Worker Assignment\n");
    for (int i = 0; i < NWORKERS[idx]; i++)
    {
        printf("%d: ", i);
        for (int j = 0; j < ntodo[i][idx]; j++)
        {
            printf("%d ", todo[i][j][idx]);
        }
        printf("\n");
    }
    printf("\n");
}

int bookkeeping(char *filename, int idx)
{
    int fd;
    FILE *fp;

    fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        perror("manager: open");
        return -1;
    }

    fp = fdopen(fd, "r");
    fscanf(fp, "%d %d", &NPARTS[idx], &NWORKERS[idx]);

    // while(!feof(fp)/*EOF is not reached*/){
    // feof() becomes true only AFTER reading past the end of file. So this conditon is wrong
    // We check by reading the return value of scanf
    int p, w;
    while (fscanf(fp, "%d %d", &p, &w) == 2)
    {
        int d;
        todo[w][ntodo[w][idx]][idx] = p;
        ntodo[w][idx]++;
        do
        {
            fscanf(fp, "%d", &d);

            if (d != -1)
            {
                D[p][nD[p][idx]][idx] = d;
                nD[p][idx]++;
                P[d][nP[d][idx]][idx] = p;
                nP[d][idx]++;
            }
        } while (d != -1);
    }
    fclose(fp); // closes fd also
    return 1;
}

void manager(int nfoocars, int nbarcars, char *foofile, char *barfile)
{
    production_over = 0;
    int todo_foocar = nfoocars;
    int todo_barcar = nbarcars;
    printf("# FOOCARS => %d && # BARCARS => %d Foofile => %s Barfile => %s\n", nfoocars, nbarcars, foofile, barfile);

    // Step 1: Initial Bookeeping
    init_bookkeep();
    printf("+++ Foocar\n");
    bookkeeping(foofile, 0);
    printf("+++ Barcar\n");
    bookkeeping(barfile, 1);

    // For Debugging
    printbookkeep(0);
    printbookkeep(1);

    M = (NWORKERS[0] > NWORKERS[1]) ? NWORKERS[0] : NWORKERS[1];

    // Initializing all CV, mutex and barrier
    pthread_mutex_init(&mtx, NULL); // the mutex is initialized in the unlocked state by default
    pthread_barrier_init(&eop, NULL, M + 1);
    pthread_barrier_init(&bop, NULL, M + 1);
    for (int i = 0; i < M; i++)
    {
        pthread_cond_init(&cnd[i], NULL);
    }

    // Creating M worker thread and passing the id of worker as the argument
    pthread_t th[M];

    for (int i = 0; i < M; i++)
    {
        int *id = malloc(sizeof(int));
        *id = i;
        if (pthread_create(&th[i], NULL, worker, id) != 0)
        {
            perror("Failed to created thread");
            exit(1);
        }
    }

    for (int i = 0; i < (nfoocars + nbarcars); i++)
    {
        // Step 1: maintain global arrays
        pthread_mutex_lock(&mtx);
        init_status();
        pthread_mutex_unlock(&mtx);

        // Step 2: Set the current car
        if (todo_barcar == 0 || !(i % 2))
        {
            todo_foocar--;
            current_car = 0;
        }
        else if (todo_foocar == 0 || (i % 2))
        {
            todo_barcar--;
            current_car = 1;
        }

        if (current_car == 0)
            printf("+++ Production of a foocar begins\n");
        else
            printf("+++ Production of a barcar begins\n");
        printf("\n");
        for (int i = 0; i < M; i++)
        {
            printf("WORKER %d ", i);
        }
        printf("\n");

        for (int i = 0; i < M; i++)
        {
            printf("-------- ");
        }
        printf("\n");
        pthread_barrier_wait(&bop); // start the production
        pthread_barrier_wait(&eop);  // wait for the works to finish
        printf("\n\n");
    }

    pthread_mutex_lock(&mtx);
    production_over = 1;
    pthread_mutex_unlock(&mtx);
    for (int i = 0; i < M; i++)
    {
    printf("WORKER %d ", i);
    }
    printf("\n");

    for (int i = 0; i < M; i++)
    {
    printf("-------- ");
    }
    printf("\n");
    pthread_barrier_wait(&bop);

    // main thread waits until worker thread i terminates
    // By default threads are joinable unless you detach them
    for (int i = 0; i < M; i++)
    {
        pthread_join(th[i], NULL);
    }

    printf("+++ All productions completed\n");

    // Destorying the CV, barrier and mutex
    for (int i = 0; i < M; i++)
    {
        pthread_cond_destroy(&cnd[i]);
    }
    pthread_mutex_destroy(&mtx);
    pthread_barrier_destroy(&bop);
    pthread_barrier_destroy(&eop);

    return;
}