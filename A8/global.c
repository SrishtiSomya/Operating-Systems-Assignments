#include "global.h"

int M, N, R;

int TOTAL[MAXM];
int AVAILABLE[MAXM];
int ALLOCATION[MAXN][MAXM];
int REQUEST[MAXN][MAXM];
int RELEASE_MAT[MAXN][MAXM];

int STATUS[MAXN];
int NACTIVE;

int REQFROM;
int REQTYPE;

int RQ[MAXN];
int RQ_front, RQ_back;

pthread_mutex_t RMTX;
pthread_mutex_t SMTX;
pthread_cond_t  SCND;
pthread_mutex_t AMTX;
pthread_cond_t  ACND;
pthread_mutex_t WMTX[MAXN];
pthread_cond_t  WCND[MAXN];

pthread_t worker_tid[MAXN];
pthread_t dlhandler_tid;

void rq_push(int id) {
    RQ[RQ_back++] = id;
}

int rq_empty() {
    return RQ_front == RQ_back;
}

int rq_size() {
    return RQ_back - RQ_front;
}

void print_wait_queue() {
    printf("   Workers waiting: ( ");
    for (int i = RQ_front; i < RQ_back; ++i) {
        printf("%d ", RQ[i]);
    }
    printf(")\n");
    fflush(stdout);
}
