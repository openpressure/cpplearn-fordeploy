#include <stdio.h>

int main() {
    int num, size[6], pen, smin, penmin, total=0;
    scanf("%d", &num);
    for (int i = 0; i < 6; i++) {
        scanf("%d", &size[i]);
    }
    scanf("%d %d", &smin, &penmin);
    for (int i = 0; i < 6; i++) {
        total += size[i] / smin + (size[i] % smin != 0);
    }
    printf("%d\n", total);
    printf("%d %d", num/penmin, num%penmin);

}