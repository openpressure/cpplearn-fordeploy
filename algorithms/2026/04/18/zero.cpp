#include <iostream>
#include <stack>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    cin >> t;
    stack<int> s;
    int sum = 0;
    while(t--) {
        int tmp;
        cin >> tmp;
        if (tmp==0) {
            sum -= s.top();
            s.pop();
        } else {
            s.push(tmp);
            sum += tmp;
        }
    }
    cout << sum;
}