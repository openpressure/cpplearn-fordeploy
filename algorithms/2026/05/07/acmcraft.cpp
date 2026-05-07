#include <queue>
#include <vector>
#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;
    while(t--) {
        int n,k,w;
        cin >> n >> k;
        vector<int> weight(n+1);
        vector<vector<int>> graph(n+1);
        vector<int> indegree(n+1,0);
        vector<int> cost(n+1,0);
        queue<int> q;
        for(int i=1;i<=n;i++) {
            cin >> weight[i];
        }
        for(int i=0;i<k;i++) {
            int u,v;
            cin >> u >> v;
            graph[u].push_back(v);
            indegree[v]++;
        }
        cin >> w;
        for(int i=1;i<=n;i++) {
            if(indegree[i]==0) {
                q.push(i);
                cost[i] = weight[i]; //init
        }
        while(!q.empty()) {
            int cur = q.front();
            q.pop();
            
            for(int next : graph[cur]) {
                cost[next] = cost[cur]+cost[next];
                indegree[next]--;

                if(indegree[next]==0) {
                    q.push(next);
                }
            }
        }
        cout << cost[w] << '\n';
    }
}