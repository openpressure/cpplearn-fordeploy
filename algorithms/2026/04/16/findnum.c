#include <stdio.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

int solve(int *arr, int n, int target) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr[mid] == target) return 1;
        else if (arr[mid] < target) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

int main() {
    int t,m,find;
    scanf("%d",&t);
    int list[t];
    for (int i = 0; i < t; i++) {
        scanf("%d", &list[i]);
    }
    qsort(list, t, sizeof(int), cmp);

    scanf("%d", &m);
    for (int j = 0; j < m; j++) {
        scanf("%d", &find);
        printf("%d\n", solve(list, t, find));
    }
    return 0;
}