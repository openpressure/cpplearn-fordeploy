#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
using namespace std;
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,m;
    cin >> n >> m;
    vector<int> arr(n);
    iota(arr.begin(), arr.end(), 1); // 1, 2, ..., n
    int cur = 0;
    int rslt = 0;
    while (m--) {
        int target;
        cin >> target;
        int idx = lower_bound(arr.begin(), arr.end(), target) - arr.begin();
        int sz = (int)arr.size();
        int dist = (idx - cur + sz) % sz;
        rslt += min(dist, sz - dist);
        arr.erase(arr.begin() + idx);
        if (!arr.empty()) {
            cur = idx % (int)arr.size();
        }
    }
    cout << rslt << '\n';
    return 0;
}