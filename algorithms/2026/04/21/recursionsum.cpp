#include <iostream>
#include <algorithm>
using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL); // IO Optimization
    int n;
    long long result=0;
    cin >> n;
    int arr[n];
    for(int i=0;i<n;i++) {
        int num;
        cin >> num;
        arr[i] = num;
    }
    sort(arr, arr+n);
    for(int i=0;i<n;i++) {
        result += (long long)arr[i]*(n-i);
    }
    cout << result << '\n';
    return 0;
}