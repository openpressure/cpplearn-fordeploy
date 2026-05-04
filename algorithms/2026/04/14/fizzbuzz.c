#include <stdio.h>

int main() {
    int num;
    char ch;
    for (int i = 0; i < 3; i++) {
        if (scanf("%d", &num) == 1) {
                if ((num+3-i) % 15 == 0) {
                    printf("FizzBuzz");
                } else if ((num+3-i) % 3 == 0) {
                printf("Fizz");
            } else if ((num+3-i) % 5 == 0) {
                printf("Buzz");
            } else {
                printf("%d", num+3-i);
            }
            break;break;

        } else {
            while ((ch = getchar()) != '\n' && ch != EOF) {
                ;
            }
        }
    }
    return 0;
}

