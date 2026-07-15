#include "global.h"

int detect_deadlock(int *finish_seq, int *finish_seq_len) {
    int work[MAXM];
    memcpy(work, AVAILABLE, M * sizeof(int));

    int finish[MAXN];
    for (int i = 0; i < N; ++i) {
        finish[i] = (STATUS[i] == EXITED) ? 1 : -1;
    }

    *finish_seq_len = 0;
    int progress = 1;

    while (progress) {
        progress = 0;
        for (int i = 0; i < N; ++i) {
            if (finish[i] == 1) {
                continue;
            }

            int waiting = 0;
            for (int q = RQ_front; q < RQ_back; ++q) {
                if (RQ[q] == i) {
                    waiting = 1;
                    break;
                }
            }

            int can_proceed;
            if (!waiting) {
                can_proceed = 1;
            } else {
                can_proceed = 1;
                for (int j = 0; j < M; ++j) {
                    if (REQUEST[i][j] > work[j]) {
                        can_proceed = 0;
                        break;
                    }
                }
            }

            if (can_proceed) {
                for (int j = 0; j < M; ++j) {
                    work[j] += ALLOCATION[i][j];
                }
                finish[i] = 1;
                finish_seq[(*finish_seq_len)++] = i;
                progress = 1;
            }
        }
    }

    for (int i = 0; i < N; ++i) {
        if (STATUS[i] == ACTIVE && finish[i] != 1) {
            return 1;
        }
    }

    return 0;
}

void serve_pending_requests() {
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

void *dlhandler_thread(void *arg) {
    while (1) {
        sleep(1);

        pthread_mutex_lock(&RMTX);

        if (NACTIVE == 0) {
            pthread_mutex_unlock(&RMTX);

            pthread_mutex_lock(&AMTX);

            REQTYPE = QUIT;

            pthread_mutex_lock(&SMTX);
            pthread_cond_signal(&SCND);
            pthread_mutex_unlock(&SMTX);

            pthread_cond_wait(&ACND, &AMTX);
            pthread_mutex_unlock(&AMTX);

            return NULL;
        }

        printf("   Deadlock detection in progress\n");
        fflush(stdout);

        int finish_seq[MAXN], flen = 0;
        int dl = detect_deadlock(finish_seq, &flen);

        printf("   Finish sequence: ");
        for (int i = 0; i < flen; ++i) {
            printf("%d ", finish_seq[i]);
        }
        printf("\n");
        fflush(stdout);

        if (!dl) {
            printf("   No deadlock detected\n");
            fflush(stdout);
            pthread_mutex_unlock(&RMTX);
            continue;
        }

        while (dl) {
            printf("   Deadlock detected\n");

            printf("   Allocation status: ");
            for (int i = 0; i < N; ++i) {
                if (STATUS[i] == EXITED) {
                    continue;
                }
                int total = 0;
                for (int j = 0; j < M; ++j) {
                    total += ALLOCATION[i][j];
                }
                printf("%d:%d ", i, total);
            }
            printf("\n");
            fflush(stdout);

            int in_finish[MAXN] = {0};
            for (int i = 0; i < flen; ++i) {
                in_finish[finish_seq[i]] = 1;
            }

            int victim = -1, victim_alloc = -1;

            for (int i = 0; i < N; ++i) {
                if (STATUS[i] == EXITED || in_finish[i]) {
                    continue;
                }

                int in_wait = 0;
                for (int k = RQ_front; k < RQ_back; ++k) {
                    if (RQ[k] == i) {
                        in_wait = 1;
                        break;
                    }
                }
                if (!in_wait) {
                    continue;
                }

                int total = 0;
                for (int j = 0; j < M; ++j) {
                    total += ALLOCATION[i][j];
                }

                if (total > victim_alloc ||
                    (total == victim_alloc && i < victim)) {
                    victim = i;
                    victim_alloc = total;
                }
            }

            if (victim == -1) {
                break;
            }

            printf("   Preempting resources from worker %d with %d resources\n",
                   victim, victim_alloc);
            fflush(stdout);

            for (int j = 0; j < M; ++j) {
                AVAILABLE[j] += ALLOCATION[victim][j];
                ALLOCATION[victim][j] = 0;
            }

            serve_pending_requests();

            flen = 0;
            dl = detect_deadlock(finish_seq, &flen);

            printf("   Deadlock detection in progress\n");
            printf("   Finish sequence: ");
            for (int i = 0; i < flen; ++i) {
                printf("%d ", finish_seq[i]);
            }
            printf("\n");
            fflush(stdout);

            if (!dl) {
                printf("   No deadlock detected\n");
            }
            fflush(stdout);
        }

        pthread_mutex_unlock(&RMTX);
    }
    return NULL;
}
