#include <iostream>
#include <deque>
#include <string>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;
    deque<int> arr;
    while(t--) {
        string p;
        int n;
        char ch; //DROP
        cin >> p >> n;
        arr.clear();
        cin >> ch; //read '['
        for(int i=0;i<n;i++) {
            int tmp;
            cin >> tmp;
            arr.push_back(tmp);
            cin >> ch;
        }
        if(n==0) cin >> ch; //if n==0, read ']'
        bool isReversed = false;
        bool errorFlag = false;
        for(int i=0;i<p.size();i++) {
            if(p[i]=='R') isReversed = !isReversed;
            if(p[i]=='D') {
                if(arr.empty()) {
                    errorFlag = true;
                    break;
                } else {
                    if(isReversed) {
                        arr.pop_back();
                    } else {
                        arr.pop_front();
                    }
                }
            }
        }
        if(errorFlag) {cout << "error" << '\n'; continue;}
        cout << '[';
        if(isReversed) {
            for(int i=(int)arr.size()-1;i>=0;i--) {
                cout << arr[i];
                if(i>0) cout << ',';
            }
        } else {
            for(int i=0;i<(int)arr.size();i++) {
                if(i>0) cout << ',';
                cout << arr[i];
            }
        }
        cout << ']' << '\n';
    }
}