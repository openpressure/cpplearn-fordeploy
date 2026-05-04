#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>
using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL); // IO Optimization
    int n,m;
    cin >> n >> m;
    unordered_set<string> a;
    vector<string> b;
    for(int i=0;i<n;i++) {
        string s;
        cin >> s;
        a.insert(s);
    }
    for(int i=0;i<m;i++) {
        string s;
        cin >> s;
        if(a.find(s) != a.end()) {
            b.push_back(s);
        }
    }
    sort(b.begin(), b.end());
    cout << b.size() << '\n';
    for(auto s : b) {
        cout << s << '\n';
    }
    return 0;
}