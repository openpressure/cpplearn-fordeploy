#include <iostream>
using namespace std;
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int t;
    cin >> t;
    long long tris[100];
    tris[0]=1LL; tris[1]=1LL; tris[2]=1LL; //init
    for(int i=3;i<100;i++) {
        tris[i]=tris[i-2]+tris[i-3];
    }
    while(t--) {
        int q;
        cin >> q;
        cout << tris[q-1] << '\n';
    }
    return 0;
}