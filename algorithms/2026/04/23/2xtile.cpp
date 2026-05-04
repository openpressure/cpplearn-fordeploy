#include <iostream>
using namespace std;

int main() {
    short n; cin >> n;
    short a=0,b=1; // init
    for(short i=0;i<n;i++) {
        short tmp=b;
        b=a+b;
        if(b>=10007) b-=10007;
        a=tmp;
    }
    cout << b;
    return 0;
}