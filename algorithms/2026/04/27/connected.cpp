#include <iostream>
#include <vector>
using namespace std;

int cnt=0;
vector<vector<int>> list;
vector<bool> isVisited;

void dfs(int t) {
    isVisited[t] = true;
    for(int i : list[t]) {
        if (!isVisited[i]) {
            dfs(i);
        }
    }
    return;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);
    int n,m;
    cin >> n >> m;
    list.resize(n+1);
    isVisited.resize(n+1,false);
    for (int i=0;i<m;i++) {
        int from,dest;
        cin >> from >> dest;
        list[from].push_back(dest);
        list[dest].push_back(from);
    }
    for (int i=1;i<=n;i++) {
        if(!isVisited[i]) {
            cnt++;
            dfs(i);
        }
    }
    cout << cnt;
    return 0;

}