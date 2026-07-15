#include "common.h"
#include "queue.h"

//global but static for this file only
static int shmid_rq = -1;
static int shmid_pcb = -1;
static int shmid_t = -1;
static int semid = -1;

void clean(int signo){
    semctl(semid, 0, IPC_RMID);
    shmctl(shmid_rq, IPC_RMID, NULL);
    shmctl(shmid_pcb, IPC_RMID, NULL);
    shmctl(shmid_t, IPC_RMID, NULL);
    printf("\nManager: cleaned up IPC, exiting.\n");
    exit(0);
}

int main(void){
    setvbuf(stdout, NULL, _IOLBF, 0);
    key_t key_rq, key_pcb, key_tk, key_sem;

    key_rq = ftok("manager.c", 1);
    key_pcb = ftok("manager.c", 2);
    key_tk  = ftok("manager.c", 3);
    key_sem = ftok("manager.c", 4);

    // if not successful
    if(key_rq == -1 || key_pcb == -1 || key_tk == -1 || key_sem == -1){
        perror("ftok");
        return 1;
    }

    // Create shared memory segments
    shmid_rq = shmget(key_rq, sizeof(Queue), IPC_CREAT | 0666);
    shmid_pcb = shmget(key_pcb, sizeof(PCB) * MAX_PROCESSES, IPC_CREAT | 0666);
    shmid_t = shmget(key_tk, sizeof(T_INFO), IPC_CREAT | 0666);

    // attach with memory
    Queue *rq = (Queue *)shmat(shmid_rq, NULL, 0);
    PCB *pcbs = (PCB *)shmat(shmid_pcb, NULL, 0);
    T_INFO *tinfo = (T_INFO *)shmat(shmid_t, NULL, 0);
 

    //  Intiailizing all DS
    init(rq);

    for(int i = 0; i < MAX_PROCESSES; ++i){
        pcbs[i].pid = -1;
        pcbs[i].priority = -1;
        pcbs[i].state = WAIT;
        pcbs[i].dispatch_time = -1;
    }

    tinfo->t = 0;
    tinfo->running = -1;
    tinfo->next_interrupt = -1;
    tinfo->manager_pid = getpid();
    tinfo->timer_pid = -1;

    // create semaphore set with 4 semaphores 
    semid = semget(key_sem, 4, IPC_CREAT | 0666);
    

    int vals[4] = {1,1,1,0};
    for(int i = 0; i < 4; ++i){
        semctl(semid, i, SETVAL, vals[i]);
    }

    // sigint handler
    signal(SIGINT, clean);
   
    // debug statement
    printf("Manager ready (shmid_rq=%d shmid_pcb=%d shmid_t=%d semid=%d)\n", shmid_rq, shmid_pcb, shmid_t, semid);

    // waiting forever
    while(1) pause();

    return 0;
}
