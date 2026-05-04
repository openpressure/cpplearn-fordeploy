#include <stdio.h>

typedef struct {
    int w;
    int h;
} Person;

int main() {
    int t;
    scanf("%d",&t);
    Person list[t];
    
    for(int i=0;i<t;i++) {
        scanf("%d %d", &list[i].w,&list[i].h);
    }

    for (int i=0;i<t;i++) {
        int p = 1;
        for(int j=0;j<t;j++) {
            if(list[i].h<list[j].h && list[i].w<list[j].w) {
                p++;
            }
        }
        printf("%d ",p);
    }
    return 0;
}