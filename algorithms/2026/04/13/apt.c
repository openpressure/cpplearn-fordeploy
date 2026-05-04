#include <stdio.h>

int main() {
    int n;
    scanf("%d",&n);
    while(n--) {
        int a,b;
        scanf("%d", &a);
        scanf("%d", &b);
        int apt[b];
        for (int i = 0; i < b; i++) {
            apt[i] = i + 1;
        }
        for(int k=0; k<a-1; k++) {
            for (int i=b-1; i>=0;i--) {
                for (int j=0;j<i;j++) {
                    apt[i] += apt[j];
                }
            }
        }
        printf("%d",apt[b-1]);
    }
}