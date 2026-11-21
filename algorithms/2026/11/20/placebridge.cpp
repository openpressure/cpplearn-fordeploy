//WELCOME BACK, BOJ!
#include <iostream>
#include <sstream>

using namespace std;

long long comb(int n, int m) {
    if (n > m-n) n = m-n;
    long long r = 1;
    for (int i=1; i<=n; i++) {
        r = r*(m-n+i) / i;
    }
    return r;
}

int main() {
    //FastIO
    std::ios::sync_with_stdio(false); 
    std::cin.tie(nullptr);

    size_t t;
    stringstream rslt;
    cin >> t;
    while(t--) {
        long long n,m;
        cin >> n >> m;
        rslt << comb(n,m) << '\n';
    }
    cout << rslt.str();
    return 0;
}