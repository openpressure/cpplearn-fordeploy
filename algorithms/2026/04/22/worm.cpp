#include <iostream>
#include <vector>
using namespace std;

vector<vector <int>> graph;
vector<bool> visited;
int cnt=0;

void dfs(int now) {
    visited[now]=true;
    cnt++;
    for(int i=0; i<graph[now].size(); i++) {
        int next=graph[now][i];
        if(!visited[next]) {
            dfs(next);
        }
    }
}

int main() {
    int n;
    cin >> n;

    graph.resize(n+1);
    visited.resize(n+1, false);

    int m;
    cin >> m;
    for(int i=0;i<m;i++) {
        int from,dest;
        cin >> from >> dest;
        graph[from].push_back(dest);
        graph[dest].push_back(from);
    }

    dfs(1);
    cout << cnt-1 << endl;

}