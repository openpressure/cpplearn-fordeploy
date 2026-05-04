#include <stdio.h>

int main() {
    int n;
    scanf("%d",&n);
    if (n==4||n==7) {
        printf("-1");
        return 0;
    } else {
        int cnt=0;
        while (n>0) {
            if (n%5==0) {
                cnt+=n/5;
                n=0;
            } else {
                n-=3;
                cnt++;
            }
        }
        printf("%d",cnt);
    }
    return 0;
}