#include <iostream>
#include <vector>
#include <queue>
using namespace std;

vector<vector<int>> map;
vector<vector<int>> result;
int n,m; //m:posx, n:posy

void solve(int x,int y) {
    queue<pair<int, int>> q;
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};

    q.push({x, y});

    while(!q.empty()) {
        int curX = q.front().first;
        int curY = q.front().second;
        q.pop();

        for(int i=0;i<4;i++) {
            int nextX = curX + dx[i];
            int nextY = curY + dy[i];

             //Edge
            if(map[nextX][nextY]==0) continue; //unable to move
            if(result[nextX][nextY]!=-1) continue; //isVisited

            result[nextX][nextY] = result[curX][curY] + 1;
            q.push({nextX, nextY});
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);
  
    cin >> n >> m;
    map.resize(m, vector<int>(n,0));
    result.resize(m, vector<int>(n,-1));
    int destX,destY;

    for(int i=0;i<n;i++) {
        for(int j=0;j<m;j++) {
            cin >> map[j][i];
            if(map[j][i]==2) {
                destX = j;
                destY = i;
            }
        }
    }
    result[destX][destY] = 0;
    solve(destX,destY);

    for(int i=0;i<n;i++) {
        for(int j=0;j<m;j++) {
            if(map[j][i]==0) cout << 0 << ' ';
            else cout << result[j][i] << ' ';
        }
        cout << '\n';
    }
}
