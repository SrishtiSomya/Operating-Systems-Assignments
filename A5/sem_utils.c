#include "common.h"

void P(int semid, int sem_index)
{
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = -1;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}

void V(int semid, int sem_index)
{
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = 1;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}

void Z(int semid, int sem_index)
{
    struct sembuf b;
    b.sem_num = sem_index;
    b.sem_op = 0;
    b.sem_flg = 0;
    semop(semid, &b, 1);
}
