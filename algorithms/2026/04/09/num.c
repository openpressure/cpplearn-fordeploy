#include <stdio.h>
#include <stdlib.h>

#define OUT_BUF_SIZE (1 << 20) // defines 1MB

static int write_number_line(char *dst, int value) {
    char tmp[10];
    int len = 0;

    do {
        tmp[len++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value > 0);

    for (int i = len - 1; i >= 0; --i) {
        *dst++ = tmp[i];
    }
    *dst++ = '\n';

    return len + 1;
}

int main(void) {
    int num;
    if (scanf("%d", &num) != 1) {
        return 0;
    }

    char *out = (char *)malloc(OUT_BUF_SIZE);
    if (out == NULL) {
        return 1;
    }

    size_t pos = 0;
    for (int i = 1; i <= num; ++i) {
        if (pos + 11 > OUT_BUF_SIZE) {
            fwrite(out, 1, pos, stdout);
            pos = 0;
        }
        pos += (size_t)write_number_line(out + pos, i);
    }

    if (pos > 0) {
        fwrite(out, 1, pos, stdout);
    }

    free(out);
    return 0;
}