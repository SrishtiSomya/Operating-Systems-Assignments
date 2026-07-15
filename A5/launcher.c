#include "common.h"
#include "queue.h"

int stop = 0;
void sigint(int s){ 
    stop = 1; 
}

int main(int argc, char **argv){
    setvbuf(stdout, NULL, _IOLBF, 0);

    const char *fname = "bursts10_input.txt";
    if(argc > 1) fname = argv[1];

    FILE *f = fopen(fname, "r");
    if(!f){ perror("fopen"); return 1; } 
    
    int arrivals[MAX_PROCESSES];
    int priorities[MAX_PROCESSES];
    int bursts[MAX_PROCESSES][MAXBURSTS];
    int n = 0;
    char line[2048];
    while(fgets(line, sizeof(line), f)){
        char *tok = strtok(line, " \t\n");
        if(tok == NULL) continue;

        int arrival = atoi(tok);
        if(arrival < 0) break;           
        arrivals[n] = arrival;

        tok = strtok(NULL, " \t\n");
        priorities[n] = atoi(tok);

        for(int vals = 0; vals < MAXBURSTS; ++vals){
            tok = strtok(NULL, " \t\n");
            bursts[n][vals] = atoi(tok);
        }
        n++; if(n >= MAX_PROCESSES) break;
    }

    fclose(f);
 
    key_t key_tk  = ftok("manager.c", 3);
    key_t key_sem = ftok("manager.c", 4);
    if(key_tk == -1 || key_sem == -1){ perror("ftok"); return 1; }

    int shmid_t = shmget(key_tk, sizeof(T_INFO), 0666);
    int semid   = semget(key_sem, 4, 0666);

    T_INFO *tinfo = (T_INFO *)shmat(shmid_t, NULL, 0);

    while(1){
        P(semid, SEM_T);
        int timerpid = tinfo->timer_pid;
        V(semid, SEM_T);
        if(timerpid != -1) break;
        usleep(DELAY);
    }

    signal(SIGINT, sigint);

    pid_t children[MAX_PROCESSES];
    for(int i=0;i<n;i++) children[i] = -1;

    printf("[0] Launcher Ready\n");

    int local_time = 0;
    int next = 0;

    while(next < n && !stop){
        usleep(DELTA);
        struct sembuf z = { SEM_SYNC, 0, 0 };
        semop(semid, &z, 1);           
        P(semid, SEM_T);
        local_time = tinfo->t;
        V(semid, SEM_T);
        usleep(DELAY);                
        while(next < n && !stop && local_time >= arrivals[next]){
            pid_t pid = fork();
            if(pid == 0){

                char arg0[16], arg1[16], arg2[16];
                snprintf(arg0, sizeof(arg0), "%d", next);
                snprintf(arg1, sizeof(arg1), "%d", arrivals[next]);
                snprintf(arg2, sizeof(arg2), "%d", priorities[next]);
                int total = 4 + MAXBURSTS;
                char **args = malloc((total+1) * sizeof(char*));
                args[0] = "./process";
                args[1] = strdup(arg0);
                args[2] = strdup(arg1);
                args[3] = strdup(arg2);
                for(int j=0;j<MAXBURSTS;j++){
                    char buf[32]; snprintf(buf, sizeof(buf), "%d", bursts[next][j]);
                    args[4+j] = strdup(buf);
                }
                args[total] = NULL;
                execv("./process", args);
                perror("execv");
                _exit(1);
            } else if(pid > 0){
                children[next] = pid;
                printf("[%d] Process %d: Arrival with priority = %d\n", local_time, next, priorities[next]);
                fflush(stdout);
            }
            next++;
        }
    }

    //  waiting for children 
    for(int i=0;i<n;i++){
        if(children[i] > 0) waitpid(children[i], NULL, 0);
    }

    printf("\t\t\t[Launcher] All processes exited\n");

    // sending sigint to manager and timer
    P(semid, SEM_T);
    int mgr = tinfo->manager_pid;
    int tim = tinfo->timer_pid;
    V(semid, SEM_T);

    if(tim > 0) kill(tim, SIGINT);
    if(mgr > 0) kill(mgr, SIGINT);

    return 0;
}
