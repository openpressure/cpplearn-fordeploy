#include <iostream>
#include <cmath>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);
    int n;
    cin >> n;
    if(n==0) {cout << 0; return 0;}
    if((int)sqrt(n)*(int)sqrt(n)==n) {cout << 1; return 0;}
    for(int i=1;i<=sqrt(n);i++) {
        if ((int)sqrt(n-i*i)*(int)sqrt(n-i*i)==n-i*i) {cout << 2; return 0;}
    }
    while(n%4==0) {
        n /= 4;
    }
    if (n%8==7) {cout << 4; return 0;}
    cout << 3;
    return 0;
}