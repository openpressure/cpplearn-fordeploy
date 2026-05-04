#include <iostream>
using namespace std;

int main() {
    int t;
    cin >> t;
    while(t--) {

    int n;
    cin >> n;
    if(n==0) {
        cout << "1 0\n";
        continue;
    }
    if(n==1) {
        cout << "0 1\n";
        continue;
    }

    long long zero=0,one=1;
    for(int i=0;i<n-1;i++) {
        long long tmp = one;
        one = one + zero;
        zero = tmp;
    }
    cout << zero << " " << one << "\n";
}
}