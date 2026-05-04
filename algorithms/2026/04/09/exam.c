#include <stdio.h>

char classify_grade(int score) {
    int front_digit = score / 10;

    switch (front_digit) {
        case 10:
        case 9:
            return 'A';
        case 8:
            return 'B';
        case 7:
            return 'C';
        case 6:
            return 'D';
        default:
            return 'F';
    }
}

int main() {
    int num;
    if (scanf("%d", &num) != 1) return -1;
    putchar(classify_grade(num));
    return 0;
}