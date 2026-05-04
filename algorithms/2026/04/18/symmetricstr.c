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

    char tmp[105];
    while(1) {
        initStack(&s);
        fgets(tmp,sizeof(tmp),stdin);
        if (tmp[0]=='.' && (tmp[1]=='\n' || tmp[1]=='\0')) {
            break;
        }
        
        int isBalanced=1; //flag

        for (int i=0;tmp[i]!='\0';i++) {
            switch(tmp[i]) {
                case '[':
                    push(&s, 1);
                    break;
                case '(':
                    push(&s, 2);
                    break;
                case ']':
                    if(peek(&s) != 1) {
                        isBalanced = 0;
                    } else {
                        pop(&s);
                    }
                    break;
                case ')':
                    if(peek(&s) != 2) {
                        isBalanced = 0;
                    } else {
                        pop(&s);
                    }
                    break;
            }
            if (isBalanced == 0) {
                break; 
            }
        }
        if(isBalanced == 1 && isEmpty(&s)){
            printf("yes\n");
        } else{
            printf("no\n");
        }
    }
    return 0;
}
