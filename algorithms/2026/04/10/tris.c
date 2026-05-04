#include <stdio.h>

int main() {

    int a, b, c;
    do {
        scanf("%d %d %d", &a, &b, &c);
        if ((a*a + b*b == c*c) || (a*a + c*c == b*b) || (b*b + c*c == a*a)) {
            printf("right\n");
        } else {
            printf("wrong\n");
        }
    } while (a != 0 && b != 0 && c != 0);
    return 0;
}