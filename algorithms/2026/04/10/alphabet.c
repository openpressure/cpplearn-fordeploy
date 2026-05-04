#include <stdio.h>

int main(void) {
    char str[101];       // word arr
    int pos[26];         // alphabet pos arrays(key: alphabet number, value: first pos)

    for (int i = 0; i < 26; i++) {
        pos[i] = -1;
    }
    scanf("%100s", str);
    for (int i = 0; str[i] != '\0'; i++) {
        // ASCII trick
        int index = str[i] - 'a';
        if (pos[index] == -1) {
            pos[index] = i;
        }
    }
    for (int i = 0; i < 26; i++) {
        printf("%d ", pos[i]);
    }
    return 0;
}
