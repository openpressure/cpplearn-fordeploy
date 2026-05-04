#include <stdio.h>

int main() {
    int i = 9, max = 0, num, c;
    while (i--) {
        scanf("%d", &num);
        if (num >= max) {max = num; c = 9-i;}
    }
    printf("%d %d", max, c);
}