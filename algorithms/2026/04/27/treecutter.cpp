#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;

int n;
long long m;
vector<int> tree;

void dfs(int left, int right, int answer) {
    if (left > right) {
        cout << answer;
        return;
    }

    int mid = (left + right) / 2;
    long long sum = 0;
    for (int i=0; i<n; i++) {
        if (tree[i] > mid) {
            sum += tree[i] - mid;
        }
    }

    // 충분히 자를 수 있으면 높이를 더 올린다
    if (sum >= m) {
        dfs(mid+1, right, mid);
    // 부족하면 높이를 낮춘다
    } else {
        dfs(left, mid-1, answer);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); //IO optimization

    int maxHeight = 0;
    cin >> n >> m;
    tree.resize(n);
    for (int i=0; i<n; i++) {
        int size;
        cin >> size;
        tree[i] = size;
        if (size > maxHeight) maxHeight = size;
    }
    dfs(0, maxHeight, 0);
}
