#include <iostream>
#include <algorithm>
#include <cstdint>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,m,rslt=0;
    cin >> n >> m;
  
    int minPackage=INT32_MAX,minPiece=INT32_MAX;
    for(int i=0;i<m;i++) {
        int package,piece;
        cin >> package >> piece;
        if(minPackage >= package) minPackage = package;
        if(minPiece >= piece) minPiece = piece;
    }
    int minPrice = min(minPackage, minPiece*6);
    while(n>=6) {
        rslt += minPrice;
        n -= 6;
    }
    while(n>0) {
        if(minPackage <= minPiece*n) {
            rslt += minPackage;
            n -= 6;
            break;
        } else {
            rslt += minPiece;
            n--;
            continue;
        }
    }
    cout << rslt << '\n';
    return 0;
}