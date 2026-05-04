#include <iostream>
#include <vector>
#include <stack>
#include <queue>
#include <algorithm>
#include <limits>
using namespace std;
const int INF = 1e9;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N,M,V;
    cin >> N >> M >> V;
    vector<bool> visited(N+1,false);
    vector<vector<int>> graph(N+1);

    for(int i=0;i<M;i++) {
        int u,v;
        cin >> u >> v;
        graph[u].push_back(v);
        graph[v].push_back(u);
    }
    for(int i=1;i<=N;i++) {
        sort(graph[i].begin(),graph[i].end());
    }
    queue<int> q;
    stack<int> s;

    s.push(V);
    while(!s.empty()) { //DFS
        int cur = s.top();
        s.pop();
        if(visited[cur]) continue;
        visited[cur] = true;
        for(int i=(int)graph[cur].size()-1; i>=0; i--) {
            int next = graph[cur][i];
            if(!visited[next]) {
                s.push(next);
            }
        }
        cout << cur << ' ';
    }

    cout << '\n';
    q.push(V);
    fill(visited.begin(),visited.end(),0);
    visited[V] = true; //init

    while(!q.empty()) { //BFS
        int cur = q.front();
        q.pop();
        for(int next : graph[cur]) {
            if(!visited[next]) {
                q.push(next);
                visited[next] = true;
            }
        }
        cout << cur << ' '; 
    }
    return 0;

}
