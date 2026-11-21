#include <iostream>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m,l;
    cin >> m >> l;

    for(int i=l;i<=101;i++) {
        if(i==101) {
            cout << "-1";
            break;
        }
        if(i%2) { //if i is odd
            if(!(m%i) && (m/i - (i-1)/2 >= 0)) {
                for (int j=0;j<i;j++) {
                    cout << m/i - (i-1)/2 + j << ' ';
                }
                break;
            } else continue;

        } else { //if i is even
            if(!((m+i/2)%i) && ((m+i/2)/i - i/2 >= 0)) {
                for (int j=0;j<i;j++) {
                    cout << (m+i/2)/i - i/2 + j << ' ';
                }
                break;
            } else continue;
        }
    }
    cout << '\n';
    return 0;
}