#ifndef GLOBAL_H
#define GLOBAL_H

//including only pthread.h so that things do not get duplicated
#define _XOPEN_SOURCE 700
#include <pthread.h>

#define MAXPARTS 100
#define MAXWORKERS 20
#define MAXMSG 80

extern char line[MAXWORKERS][MAXMSG];
extern int current_car;
extern int M;
extern int production_over;
//it is defined when reading the .txt file
extern int NPARTS[2];
extern int NWORKERS[2];

enum partStatus{
    PENDING,
    DONE
};

enum workerStatus{
    START,
    WORKING,
    WAITING,
    WORKDONE
};

extern int PSTAT[MAXPARTS]; //status of all parts
extern int WSTAT[MAXWORKERS]; //status of all workers
extern int WINFO[MAXWORKERS]; //part number waiting for or working on

//both end with -1 when the the list ends
extern int D[MAXPARTS][MAXPARTS][2];
extern int nD[MAXPARTS][2];
extern int P[MAXPARTS][MAXPARTS][2];
extern int nP[MAXPARTS][2];

//workers tasks
extern int todo[MAXWORKERS][MAXPARTS][2];
extern int ntodo[MAXWORKERS][2]; // #parts each worker control

extern pthread_mutex_t mtx;  //mutual exclusion of almost everything here
extern pthread_barrier_t bop; //beginning of production
extern pthread_barrier_t eop; //end of production
extern pthread_cond_t cnd[MAXWORKERS]; //cv for each worker to start working on some part

#endif