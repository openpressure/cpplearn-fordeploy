#include <iostream>
#include <fstream>
#include <string>
using namespace std;

int main() {
    string finpath,line,changestr,tostr;
    cout << "Input file PATH: ";
    cin >> finpath;
    ifstream fin(finpath);
    if(!fin.is_open()) {
        cerr << "file PATH can't be resolved.\n";
        return 1;
    }
    cout << "==========" << endl
    << "What do you want to change?: ";
    cin >> changestr;
    cout << "To what?: ";
    cin >> tostr;
    ofstream fout(finpath + ".tmp");
    if(!fout.is_open()) {
        cerr << "output file can't be created.\n";
        return 1;
    }
    while(getline(fin,line)) {
        size_t pos=0;
        while((pos=line.find(changestr,pos)) != string::npos) {
            line.replace(pos,changestr.length(),tostr);
            pos += changestr.length();

        }
    }
    return 0;
}