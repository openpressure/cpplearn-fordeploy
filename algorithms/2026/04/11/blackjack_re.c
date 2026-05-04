#include <stdio.h>
int cardnum,num,rslt=0;

void get_minimum(int start,int picked,int sum,int card[]) {
    if (picked==3) {
        if (sum<=num&&sum>rslt) {
            rslt=sum;
            
        }
        return;
    }
    for(int i=start;i<cardnum;i++){
        get_minimum(i+1,picked+1,sum+card[i],card);
    }
}



int main() {
    scanf("%d %d",&cardnum,&num);
    int card[cardnum];
    for (int i = 0; i < cardnum; i++) {
        scanf("%d", &card[i]);
    }
    get_minimum(0,0,0,card);
    printf("%d\n",rslt);
    return 0;
}