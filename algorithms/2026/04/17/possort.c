#include <stdio.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
    int *posA = (int *)a;
    int *posB = (int *)b;
    if (posA[0]!=posB[0]) {
        return posA[0]-posB[0];
    } else {
        return posA[1]-posB[1];
    }
}

int main() {
    int t;
    scanf("%d",&t);
    int pos[t][2];
    for (int i=0;i<t;i++) {
        scanf("%d %d",&pos[i][0],&pos[i][1]);
    }
    qsort(pos,t,sizeof(pos[0]),cmp);
    for (int i=0;i<t;i++) {
        printf("%d %d\n",pos[i][0],pos[i][1]);
    }
}