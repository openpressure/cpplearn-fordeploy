#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
using namespace std;



int bfs(int (&apt)[25][25], const int x, const int y, const int n) {
    int dx[4] = {0,0,1,-1};
    int dy[4] = {1,-1,0,0}; //4-way template
    int cnt = 1;
    apt[x][y] = 0;
    queue<pair<int,int>> q;
    q.push({x,y});
    while(!q.empty()) {
        int curx = q.front().first;
        int cury = q.front().second;
        q.pop();
        for(int i=0;i<4;i++) {
            int nx = curx + dx[i];
            int ny = cury + dy[i];
            if(nx<0 || nx>=n || ny<0 || ny>=n) continue;
            if(apt[nx][ny]==1) {
                q.push({nx,ny});
                apt[nx][ny] = 0;
                cnt++;
            }
        }
    }
    return cnt;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cout.tie(nullptr);

    int n;
    cin >> n;
    int apt[25][25];
    vector<int> aptnum;

    for(int i=0;i<n;i++) {
        string c;
        cin >> c;
        for(int j=0;j<n;j++) {
            apt[i][j] = c[j]-'0';
        }
    }

    for(int i=0;i<n;i++) {
        for(int j=0;j<n;j++) {
            if(apt[i][j]==1) {
                aptnum.push_back(bfs(apt,i,j,n));
            }
        }
    }
    sort(aptnum.begin(), aptnum.end());

    cout << aptnum.size() << '\n';
    for(int i : aptnum) {
        cout << i << '\n';
    }
    return 0;

}