#include <iostream>
#include <vector>
using namespace std;

vector<vector<bool>> plane;
int white=0,blue=0;


void solve(int startX,int startY,int range) {
    if(range) {
        bool firstFlag = plane[startX][startY];
        for (int i=startX;i<startX+range;i++) {
            for (int j=startY;j<startY+range;j++) {
                if(firstFlag!=plane[i][j]) {
                    solve(startX,startY,range/2);
                    solve(startX+range/2,startY,range/2);
                    solve(startX,startY+range/2,range/2);
                    solve(startX+range/2,startY+range/2,range/2);
                    return; //Divide-and-Conquer
                }
            }
        }
        if (firstFlag) {blue++; return;} else {white++; return;}
    } else {
        return;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); //IO Optimization
    int n;
    cin >> n;
    plane.resize(n, vector<bool>(n,false));
    for(int i=0;i<n;i++) {
        for (int j=0;j<n;j++) {
            bool tmp;
            cin >> tmp;
            plane[i][j] = tmp;
        }
    }
    solve(0,0,n);
    cout << white << "\n" << blue;
    return 0;

}
