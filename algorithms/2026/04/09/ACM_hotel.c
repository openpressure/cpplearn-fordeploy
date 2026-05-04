#include <stdio.h>

int main() {
    int numCase;
    scanf("%d", &numCase);
    while (numCase--) {
        int h,w,n;
        scanf("%d %d %d", &h,&w,&n);
        int mod = n%h;
        if (mod == 0) {mod = h; n--;}
        if(n/h < 9) {
            printf("%d0%d\n",mod,n/h+1);
        }else {
            printf("%d%d\n",mod,n/h+1);
        }
    }

}