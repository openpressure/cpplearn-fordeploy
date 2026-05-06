#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int t;
    cin >> t;
    vector<int> parent(10000,-1);
    vector<char> command(10000);

    while(t--) {
        int a,b;
        cin >> a >> b;
        fill(parent.begin(),parent.end(),-1);
        
        queue<int> q;
        q.push(a);
        parent[a] = a;

        while(!q.empty()) {
            int cur = q.front();
            q.pop();

            int next[4] = {
                cur*2%10000, //d
                (cur+9999)%10000, //s
                (cur%1000)*10+cur/1000, //l
                (cur%10)*1000+cur/10 //r
            };
            char op[4] = {'D','S','L','R'};

            for(int i = 0; i < 4; i++) {
                if(parent[next[i]] == -1) {
                    parent[next[i]] = cur;
                    command[next[i]] = op[i];
                    q.push(next[i]);
                }
            }

            if(parent[b] != -1) {
                break;
            }
        }

        string answer;
        for(int cur = b; cur != a; cur = parent[cur]) {
            answer.push_back(command[cur]);
        }
        reverse(answer.begin(),answer.end());
        cout << answer << '\n';
    }
}
