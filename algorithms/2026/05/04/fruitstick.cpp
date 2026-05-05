#include <iostream>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    cin >> n;
    int other = -1; //prev fruit
    int last = -1; //latest fruit
    int lastRun = 0; //last fruit seqnum
    int current = 0;
    int best = 0;
    for (int i = 0; i < n; i++) {
        int fruit;
        cin >> fruit;
        if (fruit == last) {
            current++;
            lastRun++;
        } else if (fruit == other) {
            current++;
            other = last;
            last = fruit;
            lastRun = 1;
        } else {
            current = lastRun + 1;
            other = last;
            last = fruit;
            lastRun = 1;
        }
        if (current > best) {
            best = current;
        }
    }
    cout << best;
}
