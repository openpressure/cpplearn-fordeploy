#include <iostream>
#include <vector>
using namespace std;

vector<int> num;

void solve(int now, int max) {
    num[now]++;
    for(int i=now+1;i<=now+3&&i<=max;i++) {
        solve(i,max);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);
    int t;
    cin >> t;
    while(t--) {
        num.clear();
        int n;
        cin >> n;
        num.resize(n+1,0);
        solve(0,n);
        cout << num[n] << "\n";
    }
    return 0;
}