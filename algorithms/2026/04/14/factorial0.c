#include <stdio.h>

int main() {
    int fact,two=0,five=0;
    scanf("%d",&fact);
    for (int i=1;i<=fact;i++) {
        int tmp=i;
        while (tmp%2==0) { two++; tmp/=2; }
        while (tmp%5==0) { five++; tmp/=5; }
    }
    if (two>=five) {
        printf("%d",five);
    } else {printf("%d",two);}
    return 0;
}