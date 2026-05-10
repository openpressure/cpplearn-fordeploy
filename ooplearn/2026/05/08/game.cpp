#include <iostream>
#include <string>
#include <vector>

#include "Game.h"
#include "Input.h"

using namespace std;

int main() {
    vector<Game> games;
    bool isRunning = true;

    while (isRunning) {
        cout << "choose command [1]create new game [2]load game [3]exit\n";

        int cmd;
        if (!readInt("Command: ", cmd)) {
            continue;
        }

        if (cmd == 1) {
            cout << "choose your gameName and startMoney(string, int): ";

            string gameName;
            int startMoney;
            cin >> gameName;
            if (!readInt("Start money: ", startMoney)) {
                continue;
            }

            if (startMoney < 0) {
                cout << "Start money cannot be negative.\n";
                continue;
            }

            games.emplace_back(gameName, startMoney);

            cout << "Game created. index: " << games.size() - 1 << '\n';
        }
        else if (cmd == 2) {
            if (games.empty()) {
                cout << "No saved games.\n";
                continue;
            }

            cout << "Saved games:\n";
            for (size_t i = 0; i < games.size(); i++) {
                cout << "[" << i << "] " << games[i].getTitle() << '\n';
            }

            cout << "Choose game index: ";
            int index;
            if (!readInt("", index)) {
                continue;
            }

            if (index < 0 || index >= static_cast<int>(games.size())) {
                cout << "Invalid game index.\n";
                continue;
            }

            cout << "Loaded game:\n";
            games[index].printInfo();

            games[index].startGame();
        }
        else if (cmd == 3) {
            isRunning = false;
            cout << "Goodbye\n";
        }
        else {
            cout << "Invalid option\n";
        }
    }
}
