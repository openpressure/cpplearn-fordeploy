#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int compare_words(const void *a, const void *b) {
    const char *s1 = (const char *)a;
    const char *s2 = (const char *)b;

    int len1 = (int)strlen(s1);
    int len2 = (int)strlen(s2);

    if (len1 != len2) {
        return len1 - len2;
    }
    return strcmp(s1, s2);
}

int main() {
    int n;
    scanf("%d", &n);

    char arr[n][51];
    for (int i = 0; i < n; i++) {
        scanf("%50s", arr[i]);
    }

    qsort(arr, n, sizeof(arr[0]), compare_words);

    for (int i = 0; i < n; i++) {
        if (i == 0 || strcmp(arr[i], arr[i - 1]) != 0) {
            printf("%s\n", arr[i]);
        }
    }

    return 0;
}