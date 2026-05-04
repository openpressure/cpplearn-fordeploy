#include <stdio.h>

int main() {
    char a, *ptr;
    scanf("%c", &a);
    ptr = &a;
    printf("%d",*ptr);
    return 0;
}