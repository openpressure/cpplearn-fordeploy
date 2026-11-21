//WELCOME BACK, BOJ!

#include <iostream>
#include <sstream>

using namespace std;

int countIntersections(int x1, int y1, int rad1, int x2, int y2, int rad2) {
    if (x1==x2 && y1==y2) {
        return rad1==rad2 ? -1 : 0;
    }
    const int dx = x1-x2;
    const int dy = y1-y2;
    const int dist2 = dx*dx + dy*dy;

    const int sum = rad1+rad2;
    const int outer2 = sum*sum;
    if (dist2>=outer2) {
        return dist2==outer2 ? 1 : 0;
    }
    const int diff = rad1-rad2;
    const int inner2 = diff*diff;
    if (dist2<=inner2) {
        return dist2==inner2 ? 1 : 0;
    }
    return 2;
}

int main() {
    //FastIO
    std::ios::sync_with_stdio(false); 
    std::cin.tie(nullptr);

    size_t t=0;
    cin >> t;
    stringstream rslt;
    while(t--) {
        int x1,y1,x2,y2,rad1,rad2;
        cin >> x1 >> y1 >> rad1 >> x2 >> y2 >> rad2;
        rslt << countIntersections(x1,y1,rad1,x2,y2,rad2) << '\n';
    }
    cout << rslt.str();
}