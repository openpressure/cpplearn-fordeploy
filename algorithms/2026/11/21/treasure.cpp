#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    size_t n;
    cin >> n;
    vector<size_t> a(n), b(n);
    for(size_t i=0;i<n;i++) {
        cin >> a[i];
    }
    for(int i=0;i<n;i++) {
        cin >> b[i];
    }

    std::sort(a.begin(), a.end()); //incremental sort
    std::sort(b.begin(), b.end(), std::greater<size_t>()); //decremental sort

    size_t s;
    for(size_t i=0;i<n;i++) {
        s += a[i]*b[i];
    }
    cout << s << '\n';
    return 0;
}