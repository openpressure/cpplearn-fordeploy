#include <stdio.h>

int main() {
    int x,a,b;
    scanf("%d",&x);
    while(x--) {
        scanf("%d %d",&a,&b);
        printf("%d\n",a+b);
    }
    return 0;
}