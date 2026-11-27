//WELCOME BACK, BOJ!
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <unordered_map>

using namespace std;

int main() {
    //FastIO
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    vector<vector<char>> board(8, vector<char>(8, 'X'));

    int kr, kc, rr, rc;

    {    
        string s;
        cin >> s;
        kr = s[1] - '1';
        kc = s[0] - 'A';
        board[kr][kc] = 'K';
    }

    {
        string s;
        cin >> s;
        rr = s[1] - '1';
        rc = s[0] - 'A';
        board[rr][rc] = 'R';
    }

    const unordered_map<string, pair<int, int>> vec = {
        {"R",  { 0,  1}},
        {"L",  { 0, -1}},
        {"B",  {-1,  0}},
        {"T",  { 1,  0}},
        {"RT", { 1,  1}},
        {"LT", { 1, -1}},
        {"RB", {-1,  1}},
        {"LB", {-1, -1}},
    };

    auto in_bounds = [](int r, int c) {
        return r >= 0 && r < 8 && c >= 0 && c < 8;
    };

    cin >> n;

    while (n--) {
        string cmd;
        cin >> cmd;

        auto [dr, dc] = vec.at(cmd);
        int nkr = kr + dr;
        int nkc = kc + dc;
        if (!in_bounds(nkr, nkc)) continue;

        if (board[nkr][nkc] == 'R') {
            int nrr = rr + dr;
            int nrc = rc + dc;

            if (!in_bounds(nrr, nrc)) continue;

            swap(board[rr][rc], board[nrr][nrc]);
            rr = nrr;
            rc = nrc;
        }

        swap(board[kr][kc], board[nkr][nkc]);
        kr = nkr;
        kc = nkc;
    }

    cout << char('A' + kc) << char('1' + kr) << '\n';
    cout << char('A' + rc) << char('1' + rr) << '\n';

    //debug: board에서 A1, B2에 각각 K과 R이 있으면 성공
    // cout << board[0][0] << board[1][1] << '\n';
}