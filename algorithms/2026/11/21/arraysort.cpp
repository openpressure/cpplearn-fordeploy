#include <iostream>
#include <map>
#include <vector>
using namespace std;
int main() {
    int n;
    cin >> n;
    multimap<int, int> mm;
    for (int i=0; i<n; i++) {
        int val;
        cin >> val;
        mm.insert({val, i});
    }
    vector<int> P(n);
    int rank = 0;
    for (auto& [val, idx] : mm) {
        P[idx] = rank++;
    }
    for (int x : P) cout << x << ' ';
    return 0;
}