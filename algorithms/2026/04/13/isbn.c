#include <stdio.h>

int main() {
    char isbn[14];
    int sum=0,checksum,cp;
    scanf("%s",isbn);
    checksum = isbn[12]-'0';
    for (int i=0;i<12;i++) {
        if(isbn[i]=='*') {
            cp=i+1;
            continue;
        } else {
            sum += (isbn[i]-'0')*(1+2*((i+1)%2==0));
        }
    }
    if (cp%2==0) {
        for(int i=0;i<10;i++) {
            if((sum+3*i+checksum)%10 == 0) {
                printf("%d",i);
                return 0;
            }
        }
    } else {
        for(int i=0;i<10;i++) {
            if ((sum+i+checksum)%10 == 0) {
                printf("%d",i);
                return 0;
            }
        }
    }
}