#include <iostream>
#include <utility>
#include <cmath>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n,mn,mx,rslt=1;
    cin >> n >> mn >> mx;
    if(mn>mx) swap(mn,mx);
    while(n>1) {
        if(mn%2==1 && mx%2==0 && mx == mn+1) break;
        n = (n+1)/2;
        mn = (mn+1)/2;
        mx = (mx+1)/2;
        rslt++;
    }
    cout << rslt << '\n';
}