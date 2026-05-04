#include <iostream>
#include <cmath>
using namespace std;

int main() {
    int n,num[8192]={0};
    cin >> n;
    int originN = n;
    while(n--) {
        int tmp;
        cin >> tmp;
        num[tmp+4095]++;
    }
    long long sum = 0;
    int mid = (originN-1)/2 + 1;
    int best = 0;
    int best1 = 4096;
    bool is_second = false;
    int start, end;
    
    for (int i=0;i<8192;i++) {
        if (num[i]>0) {
            start = i-4095;
            break;
        }
    }
    
    for (int i=8191;i>=0;i--) {
        if (num[i]>0) {
            end = i-4095;
            break;
        }
    }
    
    for (int i=0;i<8192;i++) {
        sum += (long long)(i-4095)*num[i];
    }
    
    for (int i=0;i<8192;i++) {
        mid -= num[i];
        if(mid<=0) {
            mid = i-4095;
            break;
        }
    }
    
    for (int i=0;i<8192;i++) {
        if (num[i] > best) {
            best = num[i];
            best1 = i - 4095;
            is_second = false;
        } else if (num[i] == best && !is_second) {
            best1 = i - 4095;
            is_second = true;
        }
    }
    
    cout << round((double)sum/originN) << "\n" << mid << "\n" << best1 << "\n" << end-start << "\n";
}
