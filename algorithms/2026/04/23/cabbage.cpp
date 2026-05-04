#include <iostream>
#include <vector>

using namespace std;


bool field[52][52];
int m,n,k;

// 2D Movement arr
int dx[] = {0, 0, -1, 1};
int dy[] = {-1, 1, 0, 0};

void dfs(int x, int y) {
    field[x][y] = false;

    for (int i = 0; i < 4; i++) {
        int nx = x + dx[i];
        int ny = y + dy[i];

        // Recursion
        if (nx>=0 && nx<m && ny>=0 && ny<n) {
            if (field[nx][ny]) {
                dfs(nx, ny);
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); //IO Optimization

    int t;
    cin >> t;
    while (t--) {
        cin >> m >> n >> k;

        // init
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                field[i][j] = false;
            }
        }

        for (int i = 0; i < k; i++) {
            int x, y;
            cin >> x >> y;
            field[x+1][y+1] = true;
        }

        int worm_count = 0;
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (field[i][j]) {
                    worm_count++; // counts only when it's first
                    dfs(i, j);
                }
            }
        }
        cout << worm_count << "\n";
    }
    return 0;
}
