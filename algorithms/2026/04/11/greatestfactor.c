#include <stdio.h>

// 유클리드 호제법으로 최대공약수 구하기
int gcd(int a, int b) {
    while (b != 0) {
        int temp = b;
        b = a % b;
        a = temp;
    }
    return a;
}

// 최소공배수 = a * b / 최대공약수
int lcm(int a, int b) {
    return a * b / gcd(a, b);
}

int main() {
    int a, b;
    scanf("%d %d", &a, &b);

    printf("최대공약수(GCD): %d\n", gcd(a, b));
    printf("최소공배수(LCM): %d\n", lcm(a, b));

    return 0;
}