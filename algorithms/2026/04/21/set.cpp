#include <iostream>
#include <cstdio>
#include <set>
using namespace std;

int main() {
    //IO Optimization
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int t;
    cin >> t;
    set<int> num;
    while(t--) {
        string cmd;
        int val;
        cin >> cmd;
        switch(cmd[0]) {
            case 'a':
            if(cmd[1]=='d') { //add
                cin >> val;
                num.insert(val);
                break;
            }else { //all
                for(int i=1;i<=20;i++) {
                    num.insert(i);
                }
                break;
            }
            break;

            case 'r': //remove
            cin >> val;
            num.erase(val);
            break;

            case 'c': //check
            cin >> val;
            cout << num.count(val) << '\n';
            break;

            case 't': //toggle
            cin >> val;
            if (num.count(val)) {
                num.erase(val);
            } else {
                num.insert(val);
            }
            break;

            case 'e': //empty
            num.clear();
            break;
        }

    }
}