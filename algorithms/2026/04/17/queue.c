#include <stdio.h>
#include <stdlib.h>
#define MAX_SIZE 10000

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
    for (int i = 1; i <= t; i++) {
        char cmd[10];
        int val;
        scanf("%s", cmd);
        switch (cmd[0]) {
            case 'p': // push
                if(cmd[1] == 'u') {
                scanf("%d", &val);
                enqueue(&q, val);
                break;
                }else if(cmd[1] == 'o') {
                printf("%d\n", dequeue(&q));
                break;
                }
            case 's': // size
                printf("%d\n", (q.rear - q.front + MAX_SIZE) % MAX_SIZE);
                break;
            case 'e': // empty
                printf("%d\n", isEmpty(&q));
                break;
            case 'f': // front
                if (!isEmpty(&q)) {
                    printf("%d\n", q.data[q.front]);
                } else {
                    printf("-1\n");
                }
                break;
            case 'b': // back
                if (!isEmpty(&q)) {
                    printf("%d\n", q.data[(q.rear - 1 + MAX_SIZE) % MAX_SIZE]);
                } else {
                    printf("-1\n");
                }
                break;
            default:
                break;
        }
    }
}