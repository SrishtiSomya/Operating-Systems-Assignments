#include "global.h"

void *worker_thread(void *arg) {
    int tid = *(int *)arg;
    free(arg);

    srand(time(NULL) ^ (tid * 1234567));

    int req_count = 0;
    int first = 1;

    while (req_count < R) {
        usleep(200000 + rand() % 300001);

        int is_alloc = first ? 1 : (rand() % 3 == 0) ? 1 : 0;
        pthread_mutex_lock(&RMTX);

        int vec[MAXM];
        int valid;
        if (is_alloc) {
            valid = genallocationreq(TOTAL, ALLOCATION[tid], vec, M);
        } else {
            valid = genreleasereq(ALLOCATION[tid], vec, M);
        }

        if (!valid) {
            pthread_mutex_unlock(&RMTX);
            continue;
        }

        first = 0;
        req_count++;

        REQFROM = tid;
        REQTYPE = is_alloc ? ALLOCATE : RELEASE;

        if (is_alloc) {
            memcpy(REQUEST[tid], vec, M * sizeof(int));
            printf("Worker %d makes allocation request [ ", tid);
        } else {
            memcpy(RELEASE_MAT[tid], vec, M * sizeof(int));
            printf("Worker %d makes release request [ ", tid);
        }

        for (int j = 0; j < M; ++j) {
            printf("%d%s", vec[j], j < M - 1 ? ", " : "");
        }
        printf(" ]\n");
        fflush(stdout);

        pthread_mutex_lock(&AMTX);

        if (is_alloc)
            pthread_mutex_lock(&WMTX[tid]);

        pthread_mutex_lock(&SMTX);
        pthread_cond_signal(&SCND);
        pthread_mutex_unlock(&SMTX);

        pthread_cond_wait(&ACND, &AMTX);
        pthread_mutex_unlock(&AMTX);
        pthread_mutex_unlock(&RMTX);

        if (is_alloc) {
            pthread_cond_wait(&WCND[tid], &WMTX[tid]);
            pthread_mutex_unlock(&WMTX[tid]);
        }
    }

    pthread_mutex_lock(&RMTX);

    int fvec[MAXM];
    memcpy(fvec, ALLOCATION[tid], M * sizeof(int));
    memcpy(RELEASE_MAT[tid], fvec, M * sizeof(int));
    REQFROM = tid;
    REQTYPE = RELEASE;

    printf("   Worker %d going to quit\n", tid);
    printf("   Releasing allocation [ ");
    for (int j = 0; j < M; ++j) {
        printf("%d%s", fvec[j], j < M - 1 ? ", " : "");
    }
    printf(" ]\n");
    fflush(stdout);

    pthread_mutex_lock(&AMTX);

    pthread_mutex_lock(&SMTX);
    pthread_cond_signal(&SCND);
    pthread_mutex_unlock(&SMTX);

    pthread_cond_wait(&ACND, &AMTX);
    pthread_mutex_unlock(&AMTX);

    pthread_mutex_unlock(&RMTX);

    pthread_mutex_lock(&RMTX);
    STATUS[tid] = EXITED;
    NACTIVE--;
    pthread_mutex_unlock(&RMTX);

    return NULL;
}
