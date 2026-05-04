#include <stdio.h>
#include <stdlib.h>
#define MAX_SIZE 10001

typedef struct {
    int data[MAX_SIZE];
    int top;
    int size;
} Stack;

int isFull(Stack *s) {
    return s->size == MAX_SIZE;
}

int isEmpty(Stack *s) {
    return s->size == 0;
}

void initStack(Stack *s) {
    s->top = -1;
    s->size = 0;
}

int push(Stack *s, int value) {
    if (isFull(s)) {
        return -1;
    }
    s->top = (s->top + 1) % MAX_SIZE;
    s->data[s->top] = value;
    s->size++;
    return 0;
}

int pop(Stack *s) {
    if (isEmpty(s)) {
        return -1;
    }
    int value = s->data[s->top];
    s->top = (s->top - 1 + MAX_SIZE) % MAX_SIZE;
    s->size--;
    return value;
}

int peek(Stack *s) {
    if (isEmpty(s)) {
        return -1;
    }
    return s->data[s->top];
}

int main() {
    int n;
    scanf("%d", &n);
    
    Stack s;
    initStack(&s);
    
    for (int i = 0; i < n; i++) {
        char cmd[10];
        int val;
        scanf("%s", cmd);
        switch (cmd[0]) {
            case 'p': // push, pop
                if (cmd[1] == 'u') {
                    scanf("%d", &val);
                    push(&s, val);
                } else if (cmd[1] == 'o') {
                    printf("%d\n", pop(&s));
                }
                break;
            case 's': // size
                printf("%d\n", s.size);
                break;
            case 'e': // empty
                printf("%d\n", isEmpty(&s) ? 1 : 0);
                break;
            case 't': // top
                printf("%d\n", peek(&s));
                break;
            default:
                break;
        }
    }
    
    return 0;
}