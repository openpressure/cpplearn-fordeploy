#include <iostream>
#include <queue>
#include <vector>
using namespace std;

//Queue-based BFS

int main() {
    int N,K;
    cin >> N >> K;

    vector<int> dist(100001, -1);
    queue<int> q;

    dist[N] = 0;
    q.push(N);

    while (!q.empty()) {
        int cur = q.front();
        q.pop();
        if (cur==K) break;
        int nexts[3] = {cur-1, cur+1, cur*2};
        for (int next : nexts) {
            if (next<0||next>100000) continue;
            if (dist[next]!=-1) continue;

            dist[next] = dist[cur]+1;
            q.push(next);
        }
    }

    cout << dist[K];
    return 0;
}
