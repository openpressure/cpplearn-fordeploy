#include <iostream>
#include <vector>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,m,rslt=1;
    cin >> n >> m;
    vector<vector<int>> arr(n, vector<int>(m));

    for(int i=0; i<n; i++) {
        string s;
        cin >> s;
        for(int j=0; j<m; j++) {
            arr[i][j] = s[j] - '0';
        }
    }
    
    for(int sz=2; sz<min(n,m)+1; sz++) {
        for(int x1=0; x1<n-sz+1; x1++) {
            for(int y1=0; y1<m-sz+1; y1++) {
                int v = arr[x1][y1];
                if (arr[x1 + sz - 1][y1 + sz - 1] == v && arr[x1][y1 + sz - 1] == v && arr[x1 + sz - 1][y1] == v) {
                    rslt = sz*sz;
                }
            }
        }
    }
    cout << rslt << '\n';
    return 0;


}