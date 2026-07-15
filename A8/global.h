#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

#define ALLOCATE 1
#define RELEASE  2
#define QUIT     3

#define ACTIVE 1
#define EXITED 0

#define MAXN 64
#define MAXM 64

extern int M;
extern int N;
extern int R;

extern int TOTAL[MAXM];
extern int AVAILABLE[MAXM];
extern int ALLOCATION[MAXN][MAXM];
extern int REQUEST[MAXN][MAXM];
extern int RELEASE_MAT[MAXN][MAXM];

extern int STATUS[MAXN];
extern int NACTIVE;

extern int REQFROM;
extern int REQTYPE;

extern int RQ[MAXN];
extern int RQ_front, RQ_back;

extern pthread_mutex_t RMTX;

extern pthread_mutex_t SMTX;
extern pthread_cond_t  SCND;

extern pthread_mutex_t AMTX;
extern pthread_cond_t  ACND;

extern pthread_mutex_t WMTX[MAXN];
extern pthread_cond_t  WCND[MAXN];

extern pthread_t worker_tid[MAXN];
extern pthread_t dlhandler_tid;

void rq_push(int id);
int rq_empty();
int rq_size();

void print_wait_queue();

int genallocationreq(int TOT[], int ALLOC[], int REQ[], int m);
int genreleasereq(int ALLOC[], int REL[], int m);

#endif
