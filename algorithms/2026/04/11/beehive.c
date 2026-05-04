#include <stdio.h>

int main() {
    int n,cnt=0;
    scanf("%d",&n);
    if(n==1) {
        printf("1");
        return 0;
    }
    while (n > 1) {
        n -= 6+6*cnt;
        cnt++;
    }
    printf("%d", cnt+1);
    return 0;
}