#include <iostream>
#include <cmath>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    if (n == 0) {
        cout << 0;
        return 0;
    }

    int originalN = n;
    int freq[31] = {};
    long long sum = 0;
    int excl = static_cast<int>(round(originalN * 0.15));

    for (int i=0;i<originalN;++i) {
        int score;
        cin >> score;
        ++freq[score];
        sum += score;
    }

    int cut = excl;
    for (int i=1; i<=30&&cut>0; ++i) {
        int removed = min(freq[i], cut);
        freq[i] -= removed;
        sum -= 1LL * i * removed;
        cut -= removed;
    }

    cut = excl;
    for (int i = 30; i >= 1 && cut > 0; --i) {
        int removed = min(freq[i], cut);
        freq[i] -= removed;
        sum -= 1LL * i * removed;
        cut -= removed;
    }

    int remain = originalN - 2 * excl;
    cout << static_cast<int>(round(static_cast<double>(sum) / remain));
}