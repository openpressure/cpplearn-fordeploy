#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr); //IO Optimization

    int n;
    cin >> n;
    vector<int> score(n+1);
    vector<int> dp(n+1,0);

    for (int i=1;i<=n;i++) {
        cin >> score[i];
    }

    dp[1] = score[1];

    if (n >= 2) {
        dp[2] = score[1]+score[2];
    }

    for (int i=3;i<=n;i++) {
        dp[i] = max(
            dp[i-2] + score[i],
            dp[i-3] + score[i-1] + score[i]
        );
    }
    cout << dp[n];
    return 0;
}