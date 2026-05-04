#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <limits>
using namespace std;
using ll = long long;
const ll INF = numeric_limits<long long>::max();

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,m,a,b;
    cin >> n >> m;
    vector<ll> weight(n+1);
    vector<ll> dist(n+1,INF);
    vector<vector<int>> graph(n+1);
    vector<int> parent(n+1,-1);
    priority_queue<
        pair<ll,int>,
        vector<pair<ll,int>>,
        greater<pair<ll,int>>
    > pq; //init
    for(int i=1;i<=n;i++) {
        cin >> weight[i];
    }
    for(int i=0;i<m;i++) {
        int u,v;
        cin >> u >> v;
        graph[u].push_back(v);
        graph[v].push_back(u);
    }
    cin >> a>> b;
    weight[a]=0;
    dist[a]=0;
    pq.push({0,a});

    while(!pq.empty()){
        auto [curCost, curNode] = pq.top();
        pq.pop();
        if(curCost > dist[curNode]) continue; //lazy-deletion
        if(curNode==b) break;
        for(int nextNode : graph[curNode]) {
            ll nextCost = curCost+weight[nextNode];
            if(nextCost<dist[nextNode]) {
                dist[nextNode] = curCost+weight[nextNode];
                parent[nextNode] = curNode;
                pq.push({nextCost,nextNode});
            }
        }
    }

    if(dist[b]==INF) {
        cout << "-1\n";
        return -1;
    }
    vector<int> path;
    for(int node=b;node!=-1;node=parent[node]) {
        path.push_back(node);
    }
    cout << "Shortest time: " << dist[b] << '\n';
    reverse(path.begin(),path.end());
    cout << "Shortest path route: \n";
    for(int node : path) {
        cout << node << ' ';
    }
    cout << endl;
    return 0;
}