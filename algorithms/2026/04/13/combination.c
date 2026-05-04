#include <stdio.h>

int main() {
    int n,r,rslt;
    scanf("%d %d",&n,&r);
    if (r==0||r==n) {
        printf("1");
        return 0;
    }
    rslt = n;
    if(r>n/2) {
        r = n-r;
    }
    for (int i=0;i<r-1;i++) {
        rslt = rslt * (n-i-1);
    }
    for (int i=0;i<r;i++) {
        rslt = rslt / (i+1);
    }
    printf("%d",rslt);
    return 0;
}