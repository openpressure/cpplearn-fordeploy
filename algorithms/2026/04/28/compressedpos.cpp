#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    cin >> n;
    vector<int> arr(n);
    vector<int> sorted(n);

    for(int i=0;i<n;i++) {
        cin >> arr[i];
        sorted[i] = arr[i];
    }
    sort(sorted.begin(),sorted.end());

    sorted.erase(unique(sorted.begin(),sorted.end()),sorted.end()); //unique returns waste idx's start

    for(int i=0;i<n;i++) {
        int compressed = lower_bound(sorted.begin(),sorted.end(),arr[i]) - sorted.begin();
        cout << compressed << " ";
    }
    return 0;
}