#include <signal.h>
#include <sys/wait.h>
#include "cond.c"

#define EMPTY        0
#define DEMON_INSIDE 1
#define NOMAD_INSIDE 2

typedef struct {
    int state;
    int demon_count;
    int nomad_count;
    int demon_wait;
    int nomad_wait;
} house_t;

#define KEY_CV_SEM  ftok(".", 'C')
#define KEY_CV_SHM  ftok(".", 'V')
#define KEY_HOUSE   ftok(".", 'H')

const char *state_name(int s) {
    switch (s) {
        case EMPTY:        return "EMPTY";
        case DEMON_INSIDE: return "D_INSIDE";
        case NOMAD_INSIDE: return "N_INSIDE";
        default:           return "UNKNOWN";
    }
}

static cond_t   CV;
static house_t *H;

void sighandler(int s) { 
    shmdt(H); exit(0); 
}

void nomad(int id) {
    char buf[256];
    while (1) {
        cond_lock(CV);

        snprintf(buf, sizeof(buf), "Nomad %d arrives (N_CNT = %d, D_CNT = %d, state = %s)",
                 id, H->nomad_count, H->demon_count, state_name(H->state));
        printf("%80s\n", buf);
        fflush(stdout);

        if (H->state == DEMON_INSIDE) {
            H->nomad_wait++;
            snprintf(buf, sizeof(buf), "Nomad %d waits (NW_CNT = %d)", id, H->nomad_wait);
            printf("%80s\n", buf);
            fflush(stdout);
            while (H->state == DEMON_INSIDE)
                cond_wait(CV);
            H->nomad_wait--;
        }

        int first = (H->nomad_count == 0);
        H->nomad_count++;
        if (first) {
            H->state = NOMAD_INSIDE;
            if (H->nomad_wait > 0)
                cond_broadcast(CV);
        }
        snprintf(buf, sizeof(buf), "Nomad %d enters [%s] (N_CNT = %d, D_CNT = %d, state = %s)",
                 id, first ? "house empty" : "other nomads present",
                 H->nomad_count, H->demon_count, state_name(H->state));
        printf("%80s\n", buf);
        fflush(stdout);
        cond_unlock(CV);

        usleep(500000 + rand() % 500001);

        cond_lock(CV);
        H->nomad_count--;
        if (H->nomad_count == 0) H->state = EMPTY;
        snprintf(buf, sizeof(buf), "Nomad %d leaves (N_CNT = %d, D_CNT = %d, state = %s)",
                 id, H->nomad_count, H->demon_count, state_name(H->state));
        printf("%80s\n", buf);
        fflush(stdout);
        if (H->nomad_count == 0 && H->demon_wait > 0)
            cond_broadcast(CV);
        cond_unlock(CV);

        usleep(1000000 + rand() % 4000001);
    }
}

int main(int argc, char *argv[]) {
    int n = (argc > 1) ? atoi(argv[1]) : 10;

    CV.semid = semget(KEY_CV_SEM, 0, 0666);
    CV.shmid = shmget(KEY_CV_SHM, 0, 0666);
    if (CV.semid < 0 || CV.shmid < 0) { 
        perror("nomad: semget/shmget"); 
        exit(1); 
    }

    int hshmid = shmget(KEY_HOUSE, 0, 0666);
    if (hshmid < 0) { 
        perror("nomad: shmget house"); 
        exit(1); 
    }
    H = (house_t *)shmat(hshmid, NULL, 0);

    signal(SIGINT, sighandler);

    for (int i = 0; i < n; i++) {
        if (fork() == 0) {
            srand(getpid());
            nomad(i);
            exit(0);
        }
    }
    for (int i = 0; i < n; i++) wait(NULL);
    shmdt(H);
    return 0;
}
