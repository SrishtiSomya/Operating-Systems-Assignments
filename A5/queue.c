#include <stdio.h>
#include "queue.h"

void init(Queue *q){
    front(q) = -1;
    back(q) = -1;
}

int is_empty(Queue *q){
    return ((front(q)) == -1);
}

int is_full(Queue *q){
    if((front(q) == (back(q) + 1)) % (MAX_PROCESSES + 1) || (front(q) == 0 && back(q) == (MAX_PROCESSES + 1) - 1)) return 1;
    return 0;
}

int enqueue(Queue *q, int value){
    if(is_full(q)) return -1;
    //if first insertion after initializaion
    if(front(q) == -1) front(q) = 0;
    //make space for the new element
    back(q) = (back(q) + 1) % (MAX_PROCESSES + 1);
    q -> items[back(q)] = value;
    return 0;
}


int dequeue(Queue *q, int *value){
    if(is_empty(q)){
        return -1;
    }
    *value = q -> items[front(q)];
    //if it is the last elemennt, reinitialize the queue
    if(front(q) == back(q)){
        front(q) = -1;
        back(q) = -1;
    }
    else {
        front(q) = (front(q) + 1) % (MAX_PROCESSES + 1);
    }
    return 0;
}

void display(Queue *q){
    if(is_empty(q)){
        printf("Queue is empty\n");
        return;
    }

    int i = front(q);

    while(1){
        printf("%d ", q -> items[i]);
        if(i == back(q)){
            break;
        }
        i = (i + 1) % (MAX_PROCESSES + 1);
    }
    printf("\n");
    return;
}