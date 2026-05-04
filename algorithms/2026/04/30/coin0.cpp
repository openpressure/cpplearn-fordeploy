#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,k,cnt=0,idx=0;
    cin >> n >> k;
    int coin[10];
    for(int i=n-1;i>=0;i--) {
        cin >> coin[i];
    }
    while(k>0) {
        if(k-coin[idx]>=0) {
            int tmp = k/coin[idx];
            cnt += tmp;
            k %= coin[idx];
        } else idx++;
    }
    cout << cnt;
    return 0;
}