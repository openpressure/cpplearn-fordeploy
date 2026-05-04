#include <stdio.h>

int main() {
    int a,b;
    scanf("%*d");
    while(scanf("%d %d",&a,&b) == 2) {
        printf("%d",a+b);
    }
    return 0;
}