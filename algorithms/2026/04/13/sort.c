#include <stdio.h>

int main() {
    int n,tmp,arr[10000]={0};
    scanf("%d",&n);
    for (int i=0;i<n;i++) {
        scanf("%d",&tmp);
        arr[tmp-1]++;
    }
    for (int i=0;i<10000;i++) {
        for (int j=0;j<arr[i];j++) {
            printf("%d\n",i+1);
        }
    }
}