#include <stdio.h>

int main() {
    int n,cnt=0,rslt=666;
    scanf("%d",&n);
    while(cnt<n) {
        int tmp = rslt;
        while(tmp>0) {
            if((tmp%1000)==666) {
                cnt++;
                break; break;
            }
            tmp = tmp/10;
        }
        rslt++;
    }
    printf("%d",rslt-1);
    return 0;
}