#include <string.h>
#include "cond.c"

#define EMPTY  0
#define DEMON_INSIDE 1
#define NOMAD_INSIDE 2

typedef struct {
    int state;
    int demon_count;
    int nomad_count;
    int demon_wait;
    int nomad_wait;
} house_t;

#define token1  ftok(".", 'C')
#define token2  ftok(".", 'V')
#define token3   ftok(".", 'H')

static cond_t CV;
static int hshmid;

int main(void) {
    CV = cond_create(token1, token2);
    cond_init(CV);

    hshmid = shmget(token3, sizeof(house_t), IPC_CREAT | 0666);
    if (hshmid < 0) { 
        perror("manager: shmget house"); 
        exit(1); 
    }
    house_t *H = (house_t *)shmat(hshmid, NULL, 0);
    memset(H, 0, sizeof(*H));
    shmdt(H);

    printf("Manager: IPC resources created. Press Enter to terminate.\n");
    fflush(stdout);
    getchar();

    cond_destroy(CV);
    shmctl(hshmid, IPC_RMID, NULL);
    printf("Manager: IPC resources removed.\n");
    return 0;
}
