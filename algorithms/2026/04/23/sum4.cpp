#include <iostream>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);
    int n,m;
    cin >> n >> m;
    vector<int> sum(n+1,0);
    for(int i=1;i<=n;i++) {
        int num;
        cin >> num;
        sum[i]=sum[i-1]+num;
    }
    for(int i=0;i<m;i++) {
        int from,dest;
        cin >> from >> dest;
        cout << sum[dest]-sum[from-1] << "\n";
    }
    return 0;
}