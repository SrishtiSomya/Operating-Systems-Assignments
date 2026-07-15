#include "common.h"
#include "queue.h"

int keep_running = 1;

void handler(int signo){
    keep_running = 0; 
}

int main(void){
    setvbuf(stdout, NULL, _IOLBF, 0);

    key_t key_rq = ftok("manager.c", 1);
    key_t key_pcb = ftok("manager.c", 2);
    key_t key_tk  = ftok("manager.c", 3);
    key_t key_sem = ftok("manager.c", 4);

    if(key_rq == -1 || key_pcb == -1 || key_tk == -1 || key_sem == -1){ 
        perror("ftok"); 
        return 1; 
    }

    int shmid_t = shmget(key_tk, sizeof(T_INFO), 0666);
    int shmid_pcb = shmget(key_pcb, sizeof(PCB) * MAX_PROCESSES, 0666);

    int semid = semget(key_sem, 4, 0666);

    T_INFO *tinfo = (T_INFO *)shmat(shmid_t, NULL, 0);
    PCB *pcbs = (PCB *)shmat(shmid_pcb, NULL, 0);
    
    signal(SIGINT, handler);

    P(semid, SEM_T);
    tinfo -> timer_pid = getpid();
    V(semid, SEM_T);


    printf("Timer started (pid=%d). Waiting for SYNC start...\n", getpid());

    // wait for first process to arrive
    P(semid, SEM_SYNC);           
    // increment so loop works correctly
    V(semid, SEM_SYNC);          
    
    while(keep_running){

        usleep(DELTA + DELAY);

        P(semid, SEM_T);
        tinfo -> t += 1;
        int cur_t = tinfo -> t;
        int running = tinfo -> running;
        int next_intr = tinfo -> next_interrupt;
        V(semid, SEM_T);

        // send interrupt before opening window so process gets SIGUSR1 during usleep
        if(running != -1 && next_intr != -1 && cur_t == next_intr){
            P(semid, SEM_PCB);
            int victim = pcbs[running].pid;
            V(semid, SEM_PCB);
            if(victim > 0) kill(victim, SIGUSR1);
        }
 
        P(semid, SEM_SYNC);      
        usleep(DELAY);
        V(semid, SEM_SYNC);       
    }

}
