#include <stdio.h>

int main() {
    int year;
    scanf("%d", &year);
    if ((year%4) != 0) {
        putchar('0');
    } else if ((year%100) != 0) {
        putchar('1');
    } else if ((year%400) == 0) {
        putchar('1');
    } else {
        putchar('0');
    }
    return 0;
}