#include <vector>
#include <queue>
#include <iostream>
using namespace std;
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n,m,cnt=0;
    cin >> n >> m;
    vector<vector<char>> field(m,vector<char>(n));
    queue<pair<int,int>> q;
    int dx[4] = {1,-1,0,0};
    int dy[4] = {0,0,1,-1}; //init
    for(int i=0;i<n;i++) {
        for(int j=0;j<m;j++) {
            char tmp;
            cin >> tmp;
            field[j][i] = tmp;
            if(tmp=='I') {
                q.push({j,i});
                field[j][i] = 'X';
            }
        }
    }
    while(!q.empty()) { //BFS
        int x = q.front().first;
        int y = q.front().second;
        q.pop();

        for(int i=0;i<4;i++) {
            int nextX = x+dx[i];
            int nextY = y+dy[i];
            if(nextX>=m || nextX<0 || nextY>=n || nextY<0) continue;
            if(field[nextX][nextY]=='X') continue;
            q.push({nextX,nextY});
            if(field[nextX][nextY]=='P') cnt++; 
            field[nextX][nextY] = 'X';
        }

    }
    if(cnt==0) {cout << "TT"; return 0;}

    cout << cnt;
    return 0;

}