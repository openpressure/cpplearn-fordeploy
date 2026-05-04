#include <stdio.h>
#include <stdlib.h>

#define MAX_SIZE 100

typedef struct {
    int data[MAX_SIZE];
    int front;
    int rear;
} Queue;

int isEmpty(Queue* q) {
    return q->front == q->rear;
}

int isFull(Queue* q) {
    return (q->rear + 1) % MAX_SIZE == q->front;
}

void initQueue(Queue* q) {
    q->front = 0;
    q->rear = 0;
}

int enqueue(Queue* q, int item) {
    if (isFull(q)) {
        return 0;
    }
    q->data[q->rear] = item;
    q->rear = (q->rear + 1) % MAX_SIZE;
    return 1;
}

int dequeue(Queue* q, int* item) {
    if (isEmpty(q)) {
        return 0;
    }
    *item = q->data[q->front];
    q->front = (q->front + 1) % MAX_SIZE;
    return 1;
}

int main() {
    Queue q;
    int item;

    initQueue(&q);

    enqueue(&q, 10);
    enqueue(&q, 20);
    enqueue(&q, 30);

    while (!isEmpty(&q)) {
        dequeue(&q, &item);
        printf("%d ", item);
    }
    printf("\n");

    return 0;
}