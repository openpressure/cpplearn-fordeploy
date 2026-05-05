#include <iostream>
#include <fstream>
using namespace std;

int main() {
    ofstream fout("test.txt");
    if (!fout) {
        cout << "File creation failed" << endl;
        return 1;
    }
    fout << "Hello, World!";
    fout.close();
    return 0;
}