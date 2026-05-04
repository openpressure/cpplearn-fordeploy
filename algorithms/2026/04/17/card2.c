#include <stdio.h>
#include <stdlib.h>
#define MAX_SIZE 500000

typedef struct {
    int data[MAX_SIZE];
    int front;
    int rear;
} Queue;

void initQueue(Queue *q) {
    q->front = 0;
    q->rear = 0;
}

int isEmpty(Queue *q) {
    return (q->front == q->rear);
}

int isFull(Queue *q) {
    return ((q->rear + 1) % MAX_SIZE == q->front);
}

void enqueue(Queue *q, int value) {
    if (!isFull(q)) {
        q->data[q->rear] = value;
        q->rear = (q->rear + 1) % MAX_SIZE;
    }
}

int dequeue(Queue *q) {
    if (!isEmpty(q)) {
        int value = q->data[q->front];
        q->front = (q->front + 1) % MAX_SIZE;
        return value;
    }
    return -1;
}

int main() {
    int t;
    scanf("%d", &t);
    Queue q;
    initQueue(&q);
    for(int i=1; i<=t; i++) {
        enqueue(&q, i);
    }
    while(((q.rear - q.front + MAX_SIZE) % MAX_SIZE) !=1) {
        dequeue(&q);
        int temp = dequeue(&q);
        enqueue(&q, temp);
    }
    printf("%d", dequeue(&q));
    return 0;
}