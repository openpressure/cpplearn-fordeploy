#include <stdio.h>

int main() {
    int ch, sum = 0;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    while ((ch = getchar()) != '\n' && ch != EOF) {
        sum += ch - '0';
    }
    printf("%d", sum);
    return 0;
}