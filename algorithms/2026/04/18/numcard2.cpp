#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;


int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);
    int n,m;
    cin >> n;
    vector<int> list;
    for (int i=0;i<n;i++) {
        int val;
        cin >> val;
        list.push_back(val);
    }
    sort(list.begin(),list.end());
    cin >> m;
    vector<int> targets;
    for (int i=0;i<m;i++) {
        int val;
        cin >> val;
        targets.push_back(val);
    }
    for(int tmp : targets) {
        int result = upper_bound(list.begin(),list.end(),tmp) - lower_bound(list.begin(),list.end(),tmp);
        cout << result << " ";
    }
    return 0;
}