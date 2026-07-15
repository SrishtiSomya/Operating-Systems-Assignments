#include <pthread.h>
#include <stdio.h>
#include "global.h"
#include <stdlib.h>
#include <string.h>

/*
 For each worker, a condition variable cnd is to be used. Indeed, cnd[w] is the
 waiting place for the worker w (when there are PENDING prerequisites of the
 next part in the to-do list of w)
*/

void printmsg(int w, const char *msg)
{
    char formatted[MAXMSG] = {0};
    snprintf(formatted, sizeof(formatted), "%-8s", msg);
    memset(line, 0, sizeof(line));
    snprintf(line[w], MAXMSG, "%s", formatted);
    for (int i = 0; i < M; i++)
    {
        printf("%-8s ", line[i]);
    }
    printf("\n");
    fflush(stdout);
}

void printrow(void)
{
    for (int i = 0; i < M; i++)
    {
        printf("%-8s ", line[i]);
    }
    printf("\n");
    fflush(stdout);
}

void *worker(void *arg)
{
    int w = *(int *)arg;
    free(arg);

    while (1)
    {
        int c;
        pthread_barrier_wait(&bop);

        pthread_mutex_lock(&mtx);
        if(production_over)
        {
            printmsg(w, "Quit");
            pthread_mutex_unlock(&mtx);
            break;
        }
        c = current_car;
        pthread_mutex_unlock(&mtx);

        for (int i = 0; i < ntodo[w][c]; i++)
        {
            int p = todo[w][i][c];

            for (int j = 0; j < nP[p][c]; j++)
            {
                int pp = P[p][j][c];
                pthread_mutex_lock(&mtx);
                int wokeup = 0;
                while (PSTAT[pp] == PENDING)
                {
                    WSTAT[w] = WAITING;
                    WINFO[w] = p;
                    if (!wokeup)
                    {
                        char message[20] = {0};
                        snprintf(message, sizeof(message), "Wait %d", pp);
                        printmsg(w, message);
                    }
                    wokeup = 1;
                    pthread_cond_wait(&cnd[w], &mtx);
                }
                pthread_mutex_unlock(&mtx);
            }

            pthread_mutex_lock(&mtx);
            WSTAT[w] = WORKING;
            WINFO[w] = p;
            PSTAT[p] = DONE;
            memset(line, 0, sizeof(line));
            {
                char message[20] = {0};
                snprintf(message, sizeof(message), "Part %d", p);
                snprintf(line[w], MAXMSG, "%-8s", message);
            }

            for (int j = 0; j < nD[p][c]; j++)
            {
                int q = D[p][j][c];
                int alldone = 1;

                for (int k = 0; k < nP[q][c]; k++)
                {
                    int prereq_ = P[q][k][c];
                    if (PSTAT[prereq_] == PENDING)
                    {
                        alldone = 0;
                        break;
                    }
                }

                if (alldone)
                {
                    for (int k = 0; k < NWORKERS[c]; k++)
                    {
                        if (WSTAT[k] == WAITING && WINFO[k] == q)
                        {
                            pthread_cond_signal(&cnd[k]);
                            snprintf(line[k], MAXMSG, "%-8s", "Wake up");
                            
                        }
                    }
                }
            }
            printrow();
            pthread_mutex_unlock(&mtx);
        }

        pthread_mutex_lock(&mtx);
        WSTAT[w] = WORKDONE;
        printmsg(w, "All done");
        pthread_mutex_unlock(&mtx);

        pthread_barrier_wait(&eop);
    }

    return NULL;
}
