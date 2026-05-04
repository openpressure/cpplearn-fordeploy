#include <stdio.h>
int main() {
    int n, p = 0;
    scanf("%d", &n);
    for(int i=0;i<9;i++) {
        p += n;
        printf("%d * %d = %d\n",n, i+1, p);
    }
}