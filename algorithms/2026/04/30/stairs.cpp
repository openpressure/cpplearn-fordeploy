#include <iostream>
#include <vector>
using namespace std;

void dfs(const vector<int>& pt, vector<int>& maxpt, int prev, int cur) {
    if(cur<=0) return;
    if(prev!=1) {
        if(maxpt[cur]+pt[cur-1]>maxpt[cur-1]) maxpt[cur-1] = maxpt[cur]+pt[cur-1];
        dfs(pt,maxpt,1,cur-1);
    }
    if(maxpt[cur]+pt[cur-2]>maxpt[cur-2]) maxpt[cur-2] = maxpt[cur]+pt[cur-2];
    dfs(pt,maxpt,2,cur-2);
}
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;
    vector<int> pt(n+1);
    vector<int> maxpt(n+1,0);
    for(int i=1;i<=n;i++) {
        cin >> pt[i];
    }
    dfs(pt,maxpt,0,n);
    cout << maxpt[0];
    return 0;
}