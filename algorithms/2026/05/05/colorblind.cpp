#include <iostream>
#include <queue>
#include <utility>

using namespace std;

void bfs(char board[100][100], int x, int y, int n, bool colorBlind) {
    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    char target = board[x][y];
    queue<pair<int, int>> q;
    q.push({x, y});
    board[x][y] = 'X';

    while (!q.empty()) {
        int cx = q.front().first;
        int cy = q.front().second;
        q.pop();

        for (int dir = 0; dir < 4; ++dir) {
            int nx = cx + dx[dir];
            int ny = cy + dy[dir];

            if (nx < 0 || nx >= n || ny < 0 || ny >= n) {
                continue;
            }
            if (board[nx][ny] == 'X') {
                continue;
            }

            bool sameArea = false;
            if (colorBlind && (target == 'R' || target == 'G')) {
                sameArea = (board[nx][ny] == 'R' || board[nx][ny] == 'G');
            } else {
                sameArea = (board[nx][ny] == target);
            }

            if (sameArea) {
                board[nx][ny] = 'X';
                q.push({nx, ny});
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    char normal[100][100];
    char colorBlind[100][100];

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            cin >> normal[i][j];
            colorBlind[i][j] = normal[i][j];
        }
    }

    int cntNormal = 0;
    int cntColorBlind = 0;

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (normal[i][j] != 'X') {
                bfs(normal, i, j, n, false);
                ++cntNormal;
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (colorBlind[i][j] != 'X') {
                bfs(colorBlind, i, j, n, true);
                ++cntColorBlind;
            }
        }
    }

    cout << cntNormal << ' ' << cntColorBlind << '\n';

    return 0;
}
