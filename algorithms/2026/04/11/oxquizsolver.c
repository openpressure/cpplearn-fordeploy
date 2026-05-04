#include <stdio.h>

int main() {
    int n,cnt,num;
    char ch;
    scanf("%d",&n);
    getchar();
    while(n--) {
        cnt=1;
        num=0;
        while ((ch = getchar())=='O' || ch == 'X') {
            switch(ch) {
                case 'O':
                num += cnt;
                cnt++;
                break;
                case 'X':
                cnt = 1;
                break;
            }
        }
        printf("%d\n",num);
    }
}