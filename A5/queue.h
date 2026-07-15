#ifndef QUEUE_H
#define QUEUE_H

#include "common.h"

// this is how we handle the queuue as per the assignment
typedef struct {
    int items[MAX_PROCESSES + 3];
} Queue;

// Access helpers 
#define item(q, idx)  ((q)->items[(idx)])
#define front(q)      ((q)->items[MAX_PROCESSES + 1]) 
#define back(q)       ((q)->items[MAX_PROCESSES + 2])  

void init(Queue *q);

int is_empty(Queue *q);
int is_full(Queue *q);

int enqueue(Queue *q, int value);
int dequeue(Queue *q, int *value);

void display(Queue *q);

#endif
