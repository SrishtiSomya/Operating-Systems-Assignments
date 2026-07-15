#include "global.h"

int current_car;
int M;
int production_over;

char line[MAXWORKERS][MAXMSG];

int NPARTS[2];
int NWORKERS[2];

int PSTAT[MAXPARTS];
int WSTAT[MAXWORKERS];
int WINFO[MAXWORKERS];

//dependency graph
int D[MAXPARTS][MAXPARTS][2];
int nD[MAXPARTS][2]; //no. of valid entries in Dependency Graph
//Prerequisite graph
int P[MAXPARTS][MAXPARTS][2];
int nP[MAXPARTS][2]; //no. of valid entries in Prerequisite Graph

int todo[MAXWORKERS][MAXPARTS][2];
int ntodo[MAXWORKERS][2];

pthread_mutex_t mtx;
pthread_barrier_t bop;
pthread_barrier_t eop;
pthread_cond_t cnd[MAXWORKERS];