#include <stdio.h>

int main() {
    int num, r;
    char str[20];
    scanf("%d",&num);
    while(num--) {
        scanf("%d %s",&r,str);
        for(int i=0;str[i]!='\0';i++) {
            for(int j=r;j>0;j--) {
                printf("%c",str[i]);
            }
        }
        putchar('\n');
    }
    return 0;
}