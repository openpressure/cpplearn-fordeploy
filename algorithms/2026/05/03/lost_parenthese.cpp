#include <iostream>
#include <string>
#include <vector>
using namespace std;

int main() {
    string c;
    cin >> c;
    vector<pair<int,bool>> idx;
    for(int i=0;i<c.size();i++) {
        if(c[i]=='+') idx.push_back({i,true});
        if(c[i]=='-') idx.push_back({i,false});
    }
    idx.push_back({c.size(),true});
    int result=0;
    int prev=-1;
    bool idx_sec = true;
    for(pair<int,bool> tmp : idx) {
        int idx_fir = tmp.first;
        string sub = c.substr(prev+1,idx_fir-prev-1);
        int val = stoi(sub);
        if(idx_sec) {result += val;}else {result -= val;}
        prev = tmp.first;
        if(idx_sec&&tmp.second) {idx_sec = true;} else {idx_sec = false;}
    }
    cout << result;
}