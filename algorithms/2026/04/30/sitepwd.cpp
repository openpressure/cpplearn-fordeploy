#include <iostream>
#include <unordered_map>
using namespace std;
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n,m;
    cin >> n >> m;
    unordered_map<string,string> pwlist;
    for(int i=0;i<n;i++) {
        string site,pw;
        cin >> site >> pw;
        pwlist[site] = pw;
    }
    for(int j=0;j<m;j++) {
        string q;
        cin >> q;
        cout << pwlist[q] << '\n';
    }
    return 0;
}