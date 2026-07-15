
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

// For Queue Implementation
#define MAX_PROCESSES 100
#define RQ_SIZE (MAX_PROCESSES + 1)
// number of bursts per process (11 CPU + 10 IO = 21)
#define MAXBURSTS 21

// For State Implementation
#define READY 0
#define RUNNING 1
#define IO 2
#define WAIT 3
#define EXITED 4

// RR Quantum Values
#define Q0 10
#define Q1 5
#define Q2 2

// struct for PCB
typedef struct {
    int n;
    int pid; //pid of the process
    int priority;
    int state;
    int dispatch_time;  // tick when RUNNING state was last set
    int remaining;      // remaining ticks of current burst
} PCB;

// timer structure (I don't know why?)
typedef struct {
    int t;   // global time
    int running;   // serial number running or -1
    int next_interrupt;  // time for next SIGUSR1
    int manager_pid;
    int timer_pid;
} T_INFO; 

// 4 sets of semaphores
#define SEM_RQ 0
#define SEM_PCB 1
#define SEM_T 2
#define SEM_SYNC 3

void P(int semid, int sem_index);
void V(int semid, int sem_index);
void Z(int semid, int sem_index);

#define DELTA 25000   
#define DELAY 5000    

#endif  

