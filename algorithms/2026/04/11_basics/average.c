#include <stdio.h>

int main() {
    int n;
    scanf("%d",&n);
    float exam[n],m=0,sum=0;
    for(int i=0;i<n;i++) {
        scanf("%d",&exam[i]);
        if(exam[i]>=m) {
            m = exam[i];
        }
    }
    for(int j=0;j<n;j++) {
        sum += exam[j]/m*100;
    }
    printf("%f",sum/n);
}