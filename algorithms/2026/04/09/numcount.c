#include <stdio.h>

static char* utoa_dec(unsigned int x, char* p) {
    char tmp[10];
    int n = 0;

    do {
        tmp[n++] = (char)('0' + (x % 10));
        x /= 10;
    } while (x);

    while (n--) {
        *p++ = tmp[n];
    }
    return p;
}

int main(void) {
    int num;
    if (scanf("%d", &num) != 1 || num < 1) return 0;

    // 큰 출력 버퍼(1MB)
    static char out[1 << 20];
    char* p = out;
    char* end = out + sizeof(out);

    for (int i = 1; i <= num; i++) {
        // 버퍼 여유가 적으면 먼저 flush
        if (end - p < 16) {
            fwrite(out, 1, (size_t)(p - out), stdout);
            p = out;
        }

        p = utoa_dec((unsigned int)i, p);
        *p++ = '\n';
    }

    if (p != out) {
        fwrite(out, 1, (size_t)(p - out), stdout);
    }

    return 0;
}