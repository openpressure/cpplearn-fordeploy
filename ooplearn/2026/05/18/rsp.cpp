#include <iostream>
#include <string>
#include <random>
using namespace std;

mt19937 rd(random_device{}());
uniform_int_distribution<int> distInt(0,2);

int RockScissorPapaer(char a, char b) {
    if(a==b) {
        cout << "It ties";
        return 0;
    }
    switch (a) {

    case 'r': 
        if(b=='s') {
            cout << "A wins";
            return 0;
        } else {
            cout << "B wins";
            return 0;
        }
    
    case 's':
        if(b=='r') {
            cout << "B wins";
            return 0;
        } else {
            cout << "A wins";
            return 0;
        }
    case 'p':
        if(b=='r') {
            cout << "A wins";
            return 0;
        } else {
            cout << "B wins";
            return 0;
        }
    }
    cout << "Invalid Input.";
    return 0;
}

int main() {
    char list[3] = {'r','s','p'};
    char a,b = list[distInt(rd)];
    cout << "What is your choice?(r,s,p): ";
    if(!(cin >> a)) return -1;
    RockScissorPapaer(a,b);
    return 0;
}