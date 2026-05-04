#include <stdio.h>

int main() {
    int num;
    unsigned long long mod_mask;
    int distinct_count = 0;

    for (int i = 0; i < 10; i++) {
        scanf("%d", &num);
        mod_mask |= (1ULL << (num % 42));
    }
    distinct_count = __builtin_popcountll(mod_mask);
    printf("%d\n", distinct_count);

    return 0;
}