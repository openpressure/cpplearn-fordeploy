/*#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); // IO Optimization
    int n,cnt=0;
    cin >> n;
    while(n>2) {
        if(n%3==2) {
            n -= 2;
            cnt += 2;
            continue;
        }
        if(n%3==1) {
            n -= 1;
            cnt++;
            continue;
        }
        if(n%3==0) {
            n /= 3;
            cnt++;
        }
    }
    if(n==2) cnt++;

    cout << cnt;
    return 0;

}
First attempt: greedy algorithm approach */

#include <iostream>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); // IO Optimization
    int n;
    cin >> n;
    vector<int> dp(n+1, 0);
    for(int i=2; i<=n; i++) {
        dp[i] = dp[i-1] + 1;
        if(i%3==0) dp[i] = min(dp[i], dp[i/3]+1);
        if(i%2==0) dp[i] = min(dp[i], dp[i/2]+1);
    }
    cout << dp[n];
    return 0;
}
// second attempt: DP approach, bottom-up method