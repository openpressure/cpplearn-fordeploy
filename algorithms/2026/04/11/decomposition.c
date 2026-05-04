#include <stdio.h>

int main() {
    int n;
    scanf("%d",&n);
    for (int i=0;i<n;i++) {
        int tmp=i;
        int copy_i = i;
        while(copy_i!=0) {
            tmp += copy_i%10;
            copy_i = copy_i/10;
        }
        if(tmp==n) {
            printf("%d",i);
            return 0;
        }
    }
    printf("0");
    return 0;
}