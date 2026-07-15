#include "common.h"
#include "queue.h"

int interrupted = 0;
int remaining   = 0;   // global: remaining ticks of current burst
static Queue  *rq;
static PCB    *pcbs;
static T_INFO *tinfo;
static int     semid;
static int     g_id = -1;  // this process's id (set in main)

void sigusr1_handler(int s){ interrupted = 1; }

int quantum_of(int pr){ if(pr==0) return Q0; if(pr==1) return Q1; return Q2; }

void enqueue_self(int id){
    P(semid, SEM_RQ);
    enqueue(rq, id);
    V(semid, SEM_RQ);
}

void schedule_next(int caller_id){
    int next = -1;
    P(semid, SEM_RQ);
    dequeue(rq, &next);
    V(semid, SEM_RQ);

    int t, next_intr = -1;
    P(semid, SEM_T);
    t = tinfo->t;
    tinfo->running = next;
    if(next != -1) next_intr = t + quantum_of(pcbs[next].priority);
    tinfo->next_interrupt = next_intr;
    V(semid, SEM_T);

    if(next != -1){
        P(semid, SEM_PCB);
        pcbs[next].state = RUNNING;
        pcbs[next].dispatch_time = t;  
        V(semid, SEM_PCB);
        int cpu_burst = pcbs[next].remaining;
        if(caller_id == -1)
            printf("[%d] Process %d: Going from READY to RUNNING with next interrupt time = %d and burst time = %d\n", t, next, next_intr, cpu_burst);
        else
            printf("[%d] Process %d: Context switch to process %d with next interrupt time = %d and burst time = %d\n", t, caller_id, next, next_intr, cpu_burst);
    } else {
        printf("[%d] CPU goes idle\n", t);
    }
}

int main(int argc, char **argv){
    setvbuf(stdout, NULL, _IOLBF, 0);
    if(argc < 4 + MAXBURSTS){
        fprintf(stderr, "Usage: %s id arrival priority <21 bursts>\n", argv[0]);
        return 1;
    }

    int id       = atoi(argv[1]);
    int arrival  = atoi(argv[2]);
    int priority = atoi(argv[3]);
    int bursts[MAXBURSTS];
    for(int i = 0; i < MAXBURSTS; i++) bursts[i] = atoi(argv[4 + i]);

    key_t key_rq  = ftok("manager.c", 1);
    key_t key_pcb = ftok("manager.c", 2);
    key_t key_tk  = ftok("manager.c", 3);
    key_t key_sem = ftok("manager.c", 4);
    if(key_rq == -1 || key_pcb == -1 || key_tk == -1 || key_sem == -1){ perror("ftok"); return 1; }

    int shmid_rq  = shmget(key_rq,  sizeof(Queue),               0666);
    int shmid_pcb = shmget(key_pcb, sizeof(PCB) * MAX_PROCESSES, 0666);
    int shmid_t   = shmget(key_tk,  sizeof(T_INFO),              0666);
    semid         = semget(key_sem, 4, 0666);

    rq    = (Queue *) shmat(shmid_rq,  NULL, 0);
    pcbs  = (PCB *)   shmat(shmid_pcb, NULL, 0);
    tinfo = (T_INFO *)shmat(shmid_t,   NULL, 0);

    signal(SIGUSR1, sigusr1_handler);

    P(semid, SEM_PCB);
    pcbs[id].n        = id;
    pcbs[id].pid      = getpid();
    pcbs[id].priority = priority;
    pcbs[id].state    = READY;
    V(semid, SEM_PCB);

    // process 0 releases SEM_SYNC. Let us start syncing now
    if(id == 0) V(semid, SEM_SYNC);

    enqueue_self(id);
    P(semid, SEM_T);
    int running_now = tinfo->running;
    V(semid, SEM_T);
    if(running_now == -1) schedule_next(-1);

    g_id = id;
    int burst_index = 0;          // even -> CPU burst, odd -> IO burst
    remaining = bursts[0];
    P(semid, SEM_PCB); pcbs[id].remaining = remaining; V(semid, SEM_PCB);
    int local_time  = arrival;
  

    while(1){
        usleep(DELTA);
        Z(semid, SEM_SYNC);          // wait for SYNC==0 (barrier closed, t is fresh) (new operation. If we do not do this we will need two semaphores)
        P(semid, SEM_T);
        local_time = tinfo->t;
        V(semid, SEM_T);
        usleep(DELAY);                 // wait for barrier to reopen

        P(semid, SEM_PCB);
        int state = pcbs[id].state;
        int dt    = pcbs[id].dispatch_time;
        V(semid, SEM_PCB);

        if(state == READY){

            interrupted = 0;
            continue;

        } else if(state == RUNNING){
            if(local_time <= dt) continue;  // dispatch tick — first real work is next tick
            remaining--;
            if(remaining == 0){
                if(burst_index == 20){
                    // last CPU burst done  -> exit
                    printf("[%d] Process %d: CPU burst %d complete\n", local_time, id, burst_index/2);
                    P(semid, SEM_PCB);
                    pcbs[id].state = EXITED;
                    V(semid, SEM_PCB);
                    schedule_next(-1);
                    printf("\t\t\t[%d] Process %d: Exiting\n", local_time, id);
                    break;
                } else {
                    // CPU burst done -> go to IO
                    printf("[%d] Process %d: CPU burst %d complete\n", local_time, id, burst_index/2);
                    burst_index++;
                    remaining = bursts[burst_index];
                    P(semid, SEM_PCB);
                    pcbs[id].state = IO;
                    V(semid, SEM_PCB);
                    schedule_next(-1);
                }
            } else if(interrupted){
                // quantum expired mid-burst -> preempt
                interrupted = 0;
                P(semid, SEM_PCB);
                pcbs[id].state = READY;
                pcbs[id].remaining = remaining;
                V(semid, SEM_PCB);
                enqueue_self(id);
                printf("[%d] Process %d: Interrupted\n", local_time, id);
                schedule_next(id);
            }

        } else if(state == IO){
            remaining--;
            if(remaining == 0){
                // IO burst done -> back to READY
                printf("[%d] Process %d: IO burst %d complete\n", local_time, id, burst_index/2);
                burst_index++;
                remaining = bursts[burst_index];
                P(semid, SEM_PCB);
                pcbs[id].state = READY;
                pcbs[id].remaining = remaining;
                V(semid, SEM_PCB);
                enqueue_self(id);
                P(semid, SEM_T);
                int run = tinfo->running;
                V(semid, SEM_T);
                if(run == -1) schedule_next(-1);
            }

        } else {    // EXITED
            break;
        }
    }

    return 0;
}
