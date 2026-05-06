#include <iostream>
#include <queue>
#include <algorithm>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n,m;
    int board[101];
    int dist[101];
    for(int i=1;i<=100;i++) board[i]=i;
    fill(dist,dist+101,-1);
    cin >> n >> m;
    for(int i=0;i<n+m;i++) {
        int u,v;
        cin >> u >> v;
        board[u]=v;
    }
    queue<int> q;
    q.push(1);
    dist[1]=0;
    while(!q.empty()) {
        int cur = q.front();
        q.pop();

        if(cur==100) break;
        for(int i=1;i<=6;i++) {
            if(cur+i>100) continue;
            int next = board[cur+i];
            if(dist[next]==-1) {
                dist[next]=dist[cur]+1;
                q.push(next);
            }
        }
    }
    cout << dist[100];
    return 0;
}
