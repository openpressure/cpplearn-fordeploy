#include <iostream>
#include <vector>
#include <algorithm>

constexpr int LEN = 2;

using namespace std;

void erdosCalc(int curr, int depth, int S, const vector<vector<int>>& graph, vector<int>& minDist) {
    if (depth > S || depth >= minDist[curr]) {
        return;
    }

    minDist[curr] = depth;
    if (depth == S) {
        return;
    }

    for (int next : graph[curr]) {
        erdosCalc(next, depth + 1, S, graph, minDist);
    }
}

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,rslt=-1,len=2;
    cin >> n;
    vector<vector<int>> node(n);
    for(int i=0;i<n;i++) {
        string s;
        cin >> s;
        for(int j=0;j<n;j++) {
            if(s[j]=='Y') {
                node[i].push_back(j);
                node[j].push_back(i);
            }
        }
    }
    for(int i=0;i<n;i++) {
        vector<int> minDist(n, LEN + 1);
        erdosCalc(i, 0, LEN, node, minDist);

        int cnt = 0;
        for (int j = 0; j < n; j++) {
            if (minDist[j] >= 1 && minDist[j] <= LEN) {
                cnt++;
            }
        }
        if (cnt > rslt) {
            rslt = cnt;
        }
    }

    cout << rslt << '\n';
}