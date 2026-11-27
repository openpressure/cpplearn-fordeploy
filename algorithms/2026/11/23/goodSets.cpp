#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int l,n,low,high,rslt=0;

    cin >> l;
    vector<int> arr(l);
    for(int i=0;i<l;i++) {
        cin >> arr[i];
    }

    cin >> n;

    sort(arr.begin(), arr.end());
    auto lowptr = lower_bound(arr.begin(), arr.end(), n);
    auto highptr = upper_bound(arr.begin(), arr.end(), n);

    if (lowptr != arr.end() && *lowptr == n) {
        low = *lowptr;
    } else if (lowptr != arr.begin()) {
        low = *(lowptr-1);
    } else {
        low = 1;
    }
    if (highptr != arr.end()) {
        high = *highptr;
    } else {
        high = 1001;
    }

    for(int a=low+1;a<high;a++) {
        for(int b=a+1;b<high;b++) {
            if(a<=n&&n<=b) rslt++;
        }
    }
    
    cout << "[DEBUG] " << low << ' ' << n << ' ' << high << '\n';

    cout << rslt << '\n';
    return 0;
}