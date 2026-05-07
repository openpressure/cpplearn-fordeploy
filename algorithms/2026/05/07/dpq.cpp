#include <iostream>
#include <map>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;
    while(t--) {
        int k;
        cin >> k;
        map<int,int> dpq;
        for(int i=0;i<k;i++) {
            char op;
            int n;
            cin >> op >> n;
            if(op=='I') {
                dpq[n]++;
            } else {
                if (dpq.empty()) continue;

                if (n == 1) {
                    auto it = prev(dpq.end());
                    if (--(it->second) == 0) { //연산과 동시에 조건문 체크하는 영리한 기법
                        dpq.erase(it);
                    }
                } else {
                    auto it = dpq.begin();
                    if (--(it->second) == 0) {
                        dpq.erase(it);
                    }
                }
            }
        }
        if(dpq.empty()) {
            cout << "EMPTY\n";
            continue;
        }
        cout << dpq.rbegin()->first << ' ' << dpq.begin()->first << '\n';
    }
}
    