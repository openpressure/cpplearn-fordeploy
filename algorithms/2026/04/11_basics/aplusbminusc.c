#include <stdio.h>
#include <stdlib.h>
int main () {
    int a,b,c,ab;
    char str[8];
    scanf("%d %d %d", &a, &b, &c);
    snprintf(str, 32, "%d%d", a,b);
    ab = atoi(str);
    printf("%d\n", a+b-c);
    printf("%d", ab-c);
    return 0;
}