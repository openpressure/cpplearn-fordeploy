#include <stdio.h>
#include <stdlib.h>
#define MAX_SIZE 101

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
    Stack s;
    int t;
    char str[64];
    scanf("%d",&t);
    getchar();
    while(t--) {
        int isVPS=1;
        initStack(&s);
        fgets(str,sizeof(str),stdin);
        for (int i=0;(str[i]!='\n') && (str[i]!='\0');i++) {
            switch (str[i]) {
                case '(':
                push(&s,1);
                break;
                case ')':
                if(pop(&s)!=1){
                    isVPS=0;
                    break;
                }else {
                    break;
                }
            }
            if(!isVPS) {break;}

        }
        if(isVPS && isEmpty(&s)){
            printf("YES\n");
        } else{
            printf("NO\n");
        }
    }
    return 0;
}