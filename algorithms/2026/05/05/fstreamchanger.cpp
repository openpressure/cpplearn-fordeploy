#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
using namespace std;

void replaceAll(string& text, const string& from, const string& to) {
    if (from.empty()) return;

    size_t pos=0; //size_t obj? Q.

    while ((pos = text.find(from, pos)) != string::npos) {
        text.replace(pos, from.length(), to); //string::replace(startpos,changelength,changeletter)
        pos += to.length(); //mov
    }
}

int main() {
    const string inputFile="test.txt";
    const string tempFile="large.txt.tmp"; //buf

    ifstream fin(inputFile);
    if (!fin) {
        cerr << "Couldn't open file\n";
        return 1;
    }

    ofstream fout(tempFile);
    if (!fout) {
        cerr << "Couldn't create tmp buffer\n";
        return 1;
    }

    string line;

    while (getline(fin, line)) {
        replaceAll(line, "test@test.me", "actualemail@gmail.com");
        fout << line << '\n';
    }

    fin.close();
    fout.close();

    filesystem::remove(inputFile); //removes original
    filesystem::rename(tempFile, inputFile); //renames buffer to original

    return 0;
}