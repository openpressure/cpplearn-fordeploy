#include <stdio.h>

int main() {
    int num, buf, min, max;

    scanf("%d", &num);

    for (int i = 0; i < num; i++) {
        if (scanf("%d", &buf) != 1) {
            return 0;
        }

        if (i == 0) {
            min = buf;
            max = buf;
        } else {
            if (buf > max) {
                max = buf;
            } else if (buf < min) {
                min = buf;
            }
        }
    }

    printf("%d %d", min, max);
    return 0;
}