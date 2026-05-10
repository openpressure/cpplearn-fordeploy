#ifndef GAME_H
#define GAME_H

#include <string>

class Game {
private:
    std::string title;
    int money;
    bool isRunning;

    void runGame();

public:
    Game(std::string gameName, int startMoney);

    std::string getTitle() const;
    int getMoney() const;
    void setMoney(int value);
    void startGame();
    void printInfo() const;
};

#endif
