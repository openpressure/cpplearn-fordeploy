#include <iostream>
#include <deque>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    int t;
    cin >> t;
    while(t--) {
        int n,m,count=0;
        cin >> n >> m;
        deque<pair<int,int>> q;
        vector<int> prio(n);
        for (int i=0;i<n;i++) {
            int p;
            cin >> p;
            prio[i]=p;
            q.emplace_back(i,p);
        }
        sort(prio.begin(),prio.end());
        while (1) {
            if(q.front().second==prio.back()) {
                if(q.front().first==m) {
                    cout << count+1 << "\n";
                    break;
                }
                q.pop_front();
                prio.erase(prio.end()-1);
                count++;
            } else {
                q.emplace_back(q.front());
                q.pop_front();
            }
        }
    }
}