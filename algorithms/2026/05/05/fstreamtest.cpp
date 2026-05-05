#include <iostream>
#include <fstream>
using namespace std;

int main() {
    fstream file("test.txt", ios::in | ios::out);
    if (!file) {
        cout << "File not found" << endl;
        return 1;
    }
    file.seekp(0);
    file << "덮어쓰기됨";
    file.close();
    return 0;
}