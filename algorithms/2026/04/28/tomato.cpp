#include <iostream>
#include <vector>
#include <queue>
using namespace std;

int M,N,maxDay = 1;
int dx[4] = {1,-1,0,0};
int dy[4] = {0,0,1,-1};
vector<vector<int>> field;
queue<pair<int, int>> q;

void bfs() {
    while (!q.empty()) {
        int x = q.front().first;
        int y = q.front().second;
        q.pop();

        for (int i = 0; i < 4; i++) {
            int nextX = x + dx[i];
            int nextY = y + dy[i];

            if (nextX < 0 || nextX >= N || nextY < 0 || nextY >= M) continue;
            if (field[nextX][nextY] != 0) continue;

            field[nextX][nextY] = field[x][y] + 1;
            maxDay = max(maxDay, field[nextX][nextY]);
            q.push({nextX, nextY});
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    cin >> M >> N;
    field.resize(N, vector<int>(M));

    for (int i=0;i<N;i++) {
        for (int j=0;j<M;j++) {
            cin >> field[i][j];
            if (field[i][j]==1) {
                q.push({i,j});
            }
        }
    }

    bfs();

    for (int i=0;i<N;i++) {
        for (int j=0;j<M;j++) {
            if (field[i][j] == 0) {
                cout << -1;
                return 0;
            }
        }
    }

    cout << maxDay-1;
    return 0;
}