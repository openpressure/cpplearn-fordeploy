#include <vector>
#include <iostream>
#include <queue>
#include <set>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N,M,best=1e9,bestperson=0;
    cin >> N >> M;
    vector<set<int>> graph(N+1);
    vector<int> depth(N+1,0);
    vector<bool> visited(N+1,false);
    for(int i=0;i<M;i++) {
        int u,v;
        cin >> u >> v;
        graph[u].insert(v);
        graph[v].insert(u);
    }
    queue<int> q;
    for(int i=1;i<=N;i++) {
        int kevin=0;
        depth[i] = 1;
        fill(visited.begin(),visited.end(),false);
        q.push(i);
        visited[i] = true;
        while(!q.empty()) {
            int cur = q.front();
            q.pop();
            for(int next : graph[cur]) {
                if(!visited[next]) {
                    q.push(next);
                    visited[next]=true;
                    kevin += depth[cur];
                    depth[next] = depth[cur]+1;
                }
            }
        }
        if(kevin<best) {
            best = kevin;
            bestperson = i; //bottom-up strategy so when it ties, its value sticks to lowest person num.
        }
    }
    cout << bestperson;
    return 0;
}