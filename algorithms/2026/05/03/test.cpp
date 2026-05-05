#include <iostream>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int K,N;
    long long max=0;
    cin >> K >> N; //K for lannum, N for objective
    vector<int> lan(K+1);
    for(int i=1;i<=K;i++) {
        cin >> lan[i];
        if(lan[i]>max) max=lan[i]*1LL;
    }
    long long min=0;
    while(max-min!=1) {
        long long mid = (max+min)/2*1LL;
        long long cnt=0;
        for(int i=1;i<=K;i++) {
            cnt += (long long)lan[i]/mid;
        }
        if(cnt>=N) {min = mid;} else {max = mid;} //binary-tree
    }
    long long cntMax = 0;
    for(int i=1;i<=K;i++) {
        cntMax += (long long)lan[i]/max;
    }
    if(cntMax>=N) {cout << max; return 0;}
    cout << min;
    return 0;
}