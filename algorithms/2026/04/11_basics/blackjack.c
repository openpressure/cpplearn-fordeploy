#include <stdio.h>

int n, m;
int best = 0;

void dfs(int start, int picked, int sum, int card[]) {
    if (picked == 3) {
        if (sum <= m && sum > best) {
            best = sum;
        }
        return;
    }
    for (int i = start; i < n; i++) {
        dfs(i + 1, picked + 1, sum + card[i], card);
    }
}

int main() {
    scanf("%d %d", &n, &m);
    int card[n];
    for (int i = 0; i < n; i++) {
        scanf("%d", &card[i]);
    }

    dfs(0, 0, 0, card);
    printf("%d\n", best);
    return 0;
}