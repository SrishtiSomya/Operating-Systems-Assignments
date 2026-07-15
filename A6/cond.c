#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // sleep()
#include <sys/types.h> // key_t sem_t sockaddr_t
#include <sys/ipc.h> //flags - IPC_CREAT IPC_RMID
#include <sys/shm.h> //shmat shmget shmctl 
#include <sys/sem.h> //semget semop semctl struct sembuf

//structure cond_t

/*
semid 
mtx - mutual exclusion of count
cnd - this is where we wait when condition is not true
shmid
count - #processes waiting conditionally
*/

typedef struct {
    int semid; 
    int shmid;
} cond_t;

//static functions so that it is global in this file only
static void P(int semid, int sem_index){
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = -1;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}

static void V(int semid, int sem_index){
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = +1;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}

static void N(int semid, int sem_index, int c){
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = (short)c;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}

cond_t cond_create(key_t token1, key_t token2){
    cond_t CV;
    CV.semid = semget(token1, 2, IPC_CREAT|0666);
    CV.shmid = shmget(token2, sizeof(int), IPC_CREAT|0666);
    if(CV.semid < 0 || CV.shmid < 0){
        perror("cond: creation failed");
        exit(1);
    }
    return CV;
}

void cond_init(cond_t CV){
    semctl(CV.semid, 0, SETVAL, 1);
    semctl(CV.semid, 1, SETVAL, 0);
    //attach shared memory segment to the process.
    int *cnt = (int *)shmat(CV.shmid, NULL, 0);
    *cnt = 0;
    //detach the segment from the process
    shmdt(cnt);
}

void cond_lock(cond_t CV){
    P(CV.semid, 0);
}

void cond_unlock(cond_t CV){
    V(CV.semid, 0);
}

//This is an important function it makesprocess sleep until a condition becomes true.
void cond_wait(cond_t CV){
    int *cnt = (int *)shmat(CV.shmid, NULL, 0);
    (*cnt)++;
    shmdt(cnt);
    cond_unlock(CV);
    //V(mtx) and P(cnd) should be atomic otherwise it can cause lost wakeup
    //this artificially increases the time window where another process can run
    sleep(1);
    P(CV.semid, 1);
    cond_lock(CV);
    cnt = (int *)shmat(CV.shmid, NULL, 0);
    (*cnt)--;
    shmdt(cnt);
}

//signals only one waiter
void cond_signal(cond_t CV) {
    int *cnt = (int *)shmat(CV.shmid, NULL, 0);
    int c = *cnt;
    shmdt(cnt);
    if (c > 0) V(CV.semid, 1);         
}

//wakes up at waiting process
void cond_broadcast(cond_t CV) {
    int *cnt = (int *)shmat(CV.shmid, NULL, 0);
    int c = *cnt;
    shmdt(cnt);
    if (c > 0) N(CV.semid, 1, c);    
}

// Release all IPC resources 
void cond_destroy(cond_t CV) {
    semctl(CV.semid, 0, IPC_RMID);
    shmctl(CV.shmid, 0, IPC_RMID);
}
  