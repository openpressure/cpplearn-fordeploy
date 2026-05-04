#include <stdio.h>

int main() {
    char sentence[1000000];
    scanf("%[^\n]", sentence);
    int c = 0;
    for (int i = 0; sentence[i] != '\0'; i++) {
        if (sentence[i] == ' ') {
            c++;
        }
    }
    printf("%d", c + 1);
    return 0;

}