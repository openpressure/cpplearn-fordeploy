#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;

struct Meeting{
    int start;
    int end;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL); // IO Optimization

    int N,cnt=0,now=0;
    cin >> N;
    vector<Meeting> list(N);
    for(int i=0;i<N;i++) {
        cin >> list[i].start >> list[i].end;
    }
    sort(list.begin(), list.end(), [](const Meeting& a, const Meeting& b) {
        if (a.end == b.end) return a.start < b.start;
        return a.end < b.end; //lambda func for cmp: smallest to biggest in end, and if those two are the same -> choose smaller start
    });

    for(Meeting i : list) {
        if(i.end>=now) {
            cnt++;
            i.end = now; //greedy alg
        }
    }

    cout << cnt;
    return 0;
}