#include <stdio.h>
#include <stdint.h>

int main() {
    uint8_t a,b;
    scanf("%hhu %hhu", &a, &b);
    printf("%hhu", a*b);
    return 0;
}