#include <stdio.h>

int main() {
    const long long exp_base = 31;
    const long long mod = 1234567891LL;

    int n;
    long long hash = 0;
    long long power = 1;

    scanf("%d", &n);
    char str[n + 1];
    scanf("%s", str);

    for (int i = 0; i < n; i++) {
        long long value = (long long)(str[i] - 'a' + 1);
        hash = (hash + (value * power) % mod) % mod;
        power = (power * exp_base) % mod;
    }

    printf("%lld\n", hash);

}