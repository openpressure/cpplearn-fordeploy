#include "Game.h"

#include <iostream>
#include <random>

#include "Input.h"

using namespace std;

Game::Game(string gameName, int startMoney)
    : title(gameName), money(startMoney), isRunning(false) {}

string Game::getTitle() const {
    return title;
}

int Game::getMoney() const {
    return money;
}

void Game::setMoney(int value) {
    money = value;
}

void Game::startGame() {
    isRunning = true;
    runGame();
}

void Game::printInfo() const {
    cout << "Game name: " << title << '\n';
    cout << "Money: " << money << '\n';
}

void Game::runGame() {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> coin(0, 1);

    while (isRunning) {
        cout << "\n== " << title << " ==\n";
        cout << "Current money: " << money << '\n';
        cout << "choose command [1]bet [2]exit game\n";

        int cmd;
        if (!readInt("Command: ", cmd)) {
            continue;
        }

        if (cmd == 1) {
            int bet;
            if (!readInt("Bet money: ", bet)) {
                continue;
            }

            if (bet <= 0) {
                cout << "Bet must be greater than 0.\n";
                continue;
            }

            if (bet > money) {
                cout << "You cannot bet more than your current money.\n";
                continue;
            }

            bool win = coin(gen) == 1;
            if (win) {
                money += bet;
                cout << "You won. Money increased by " << bet << ".\n";
            } else {
                money -= bet;
                cout << "You lost. Money decreased by " << bet << ".\n";
            }

            if (money == 0) {
                cout << "You have no money left. Game over.\n";
                isRunning = false;
            }
        }
        else if (cmd == 2) {
            isRunning = false;
            cout << "Exit game.\n";
        }
        else {
            cout << "Invalid option.\n";
        }
    }
}
