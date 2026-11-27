//WELCOME BACK, BOJ!
#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int l;
    cin >> l;

    vector<int> arr(l);
    for (int i=0;i<l;i++) {
        cin >> arr[i];
    }

    int n;
    cin >> n;

    sort(arr.begin(), arr.end());

    auto lowptr = lower_bound(arr.begin(), arr.end(), n);
    if (lowptr != arr.end() && *lowptr == n) {
        cout << 0 << '\n';
        return 0;
    }

    int low = (lowptr == arr.begin()) ? 0 : *(lowptr - 1);
    int high = *lowptr;

    int rslt = (n - low) * (high - n) - 1;
    cout << rslt << '\n';

    return 0;
}