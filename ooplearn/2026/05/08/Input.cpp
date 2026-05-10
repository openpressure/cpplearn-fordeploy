#include "Input.h"

#include <iostream>
#include <limits>

using namespace std;

bool readInt(const string& prompt, int& value) {
    cout << prompt;

    if (cin >> value) {
        return true;
    }

    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Invalid input. Please enter an integer.\n";
    return false;
}
