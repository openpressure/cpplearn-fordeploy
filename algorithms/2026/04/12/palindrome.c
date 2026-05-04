#include <stdio.h>

int main() {
    int n;
    while (1) {
        starts:
        scanf("%d", &n);
        if (n==0) {
            return 0;
        }
    
        char str[6];
        snprintf(str, sizeof(str), "%d", n);
        for (int i = 0; i < strlen(str) / 2; i++) {
            if (str[i] != str[strlen(str) - 1 - i]) {
                printf("no\n");
                goto starts;
            }
        }
        printf("yes\n");

    }
}