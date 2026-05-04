#include <iostream>
#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <cctype>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int n,m;
    cin >> n >> m;
    vector<string> ntostr(n+1);
    unordered_map<string, int> strton(n+1);

    for(int i=1;i<=n;i++) {
        string tmp;
        cin >> tmp;
        ntostr[i] = tmp;
        strton[tmp] = i;
    }
    for(int i=0;i<m;i++) {
        string q;
        cin >> q;
        if(isdigit(q[0])) {
            int numq = stoi(q);
            cout << ntostr[numq] << '\n';
            continue;
        }
        cout << strton[q] << '\n';
    }
    return 0;
}