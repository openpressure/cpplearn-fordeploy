#include <queue>
#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;
    priority_queue<int> pq;
    while(n--) {
        int q;
        cin >> q;
        if(q==0) {
            if(pq.empty()) {
                cout << '0' << '\n'; 
            } else {
                cout << pq.top() << '\n';
                pq.pop();
            }
        } else {
            pq.push(q);
        }
    }

}