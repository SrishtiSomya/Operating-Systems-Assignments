#include "global.h"

#include "global.c"
#include "genvector.c"
#include "worker.c"
#include "dlhandler.c"

void manager_serve_pending() {
    int new_rq[MAXN];
    int new_back = 0;

    for (int k = RQ_front; k < RQ_back; ++k) {
        int tid = RQ[k];
        if (STATUS[tid] == EXITED) {
            continue;
        }

        int can_grant = 1;
        for (int j = 0; j < M; ++j) {
            if (REQUEST[tid][j] > AVAILABLE[j]) {
                can_grant = 0;
                break;
            }
        }

        if (can_grant) {
            for (int j = 0; j < M; ++j) {
                AVAILABLE[j] -= REQUEST[tid][j];
                ALLOCATION[tid][j] += REQUEST[tid][j];
            }

            printf("Worker %d granted pending request [ ", tid);
            for (int j = 0; j < M; ++j) {
                printf("%d%s", REQUEST[tid][j], j < M - 1 ? ", " : "");
            }
            printf(" ]\n");

            printf("   AVAILABLE = [ ");
            for (int j = 0; j < M; ++j) {
                printf("%d%s", AVAILABLE[j], j < M - 1 ? ", " : "");
            }
            printf(" ]\n");
            fflush(stdout);

            memset(REQUEST[tid], 0, M * sizeof(int));

            pthread_mutex_lock(&WMTX[tid]);
            pthread_cond_signal(&WCND[tid]);
            pthread_mutex_unlock(&WMTX[tid]);
        } else {
            new_rq[new_back++] = tid;
        }
    }

    RQ_front = 0;
    RQ_back = 0;
    for (int k = 0; k < new_back; ++k) {
        RQ[RQ_back++] = new_rq[k];
    }
}

void manager_loop() {
    pthread_mutex_lock(&SMTX);

    while (1) {
        pthread_cond_wait(&SCND, &SMTX);

        int req_type = REQTYPE;
        if (req_type == QUIT) {

            pthread_mutex_lock(&AMTX);
            pthread_cond_signal(&ACND);
            pthread_mutex_unlock(&AMTX);
            break;
        }

        int tid = REQFROM;

        if (req_type == RELEASE) {
            for (int j = 0; j < M; ++j) {
                AVAILABLE[j] += RELEASE_MAT[tid][j];
                ALLOCATION[tid][j] -= RELEASE_MAT[tid][j];
            }

            memset(RELEASE_MAT[tid], 0, M * sizeof(int));

            printf("   AVAILABLE = [ ");
            for (int j = 0; j < M; ++j) {
                printf("%d%s", AVAILABLE[j], j < M - 1 ? ", " : "");
            }
            printf(" ]\n");
            fflush(stdout);

            manager_serve_pending();
            print_wait_queue();

            pthread_mutex_lock(&AMTX);
            pthread_cond_signal(&ACND);
            pthread_mutex_unlock(&AMTX);
        } else {
            int can_grant = 1;
            for (int j = 0; j < M; ++j) {
                if (REQUEST[tid][j] > AVAILABLE[j]) {
                    can_grant = 0;
                    break;
                }
            }

            if (can_grant) {
                for (int j = 0; j < M; ++j) {
                    AVAILABLE[j] -= REQUEST[tid][j];
                    ALLOCATION[tid][j] += REQUEST[tid][j];
                }

                memset(REQUEST[tid], 0, M * sizeof(int));

                printf("Worker %d granted request\n", tid);
                printf("   AVAILABLE = [ ");
                for (int j = 0; j < M; ++j) {
                    printf("%d%s", AVAILABLE[j], j < M - 1 ? ", " : "");
                }
                printf(" ]\n");
                fflush(stdout);

                pthread_mutex_lock(&AMTX);
                pthread_cond_signal(&ACND);
                pthread_mutex_unlock(&AMTX);

                pthread_mutex_lock(&WMTX[tid]);
                pthread_cond_signal(&WCND[tid]);
                pthread_mutex_unlock(&WMTX[tid]);
            } else {
                printf("Worker %d has to wait\n", tid);
                rq_push(tid);
                print_wait_queue();

                pthread_mutex_lock(&AMTX);
                pthread_cond_signal(&ACND);
                pthread_mutex_unlock(&AMTX);
            }
        }
    }

    pthread_mutex_unlock(&SMTX);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s M N R\n", argv[0]);
        exit(1);
    }

    M = atoi(argv[1]);
    N = atoi(argv[2]);
    R = atoi(argv[3]);

    srand(time(NULL));

    printf("                            TOTAL = [ ");
    for (int j = 0; j < M; ++j) {
        TOTAL[j] = 8 + rand() % 25;
        AVAILABLE[j] = TOTAL[j];
        printf("%d%s", TOTAL[j], j < M - 1 ? ", " : "");
    }
    printf(" ]\n");
    fflush(stdout);

    memset(ALLOCATION, 0, sizeof(ALLOCATION));
    memset(REQUEST, 0, sizeof(REQUEST));
    memset(RELEASE_MAT, 0, sizeof(RELEASE_MAT));

    NACTIVE = N;
    for (int i = 0; i < N; ++i) {
        STATUS[i] = ACTIVE;
    }
    RQ_front = RQ_back = 0;

    pthread_mutex_init(&RMTX, NULL);
    pthread_mutex_init(&SMTX, NULL);
    pthread_cond_init(&SCND, NULL);
    pthread_mutex_init(&AMTX, NULL);
    pthread_cond_init(&ACND, NULL);
    for (int i = 0; i < N; ++i) {
        pthread_mutex_init(&WMTX[i], NULL);
        pthread_cond_init(&WCND[i], NULL);
    }

    pthread_create(&dlhandler_tid, NULL, dlhandler_thread, NULL);

    for (int i = 0; i < N; ++i) {
        int *arg = malloc(sizeof(int));
        *arg = i;
        pthread_create(&worker_tid[i], NULL, worker_thread, arg);
    }

    manager_loop();

    for (int i = 0; i < N; ++i) {
        pthread_join(worker_tid[i], NULL);
    }
    printf("   All workers left\n");
    fflush(stdout);

    pthread_join(dlhandler_tid, NULL);

    pthread_mutex_destroy(&RMTX);
    pthread_mutex_destroy(&SMTX);
    pthread_cond_destroy(&SCND);
    pthread_mutex_destroy(&AMTX);
    pthread_cond_destroy(&ACND);
    for (int i = 0; i < N; ++i) {
        pthread_mutex_destroy(&WMTX[i]);
        pthread_cond_destroy(&WCND[i]);
    }

    return 0;
}
