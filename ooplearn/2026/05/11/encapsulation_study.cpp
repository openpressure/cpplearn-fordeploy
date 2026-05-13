#include <iostream>
#include <string>
#include <random>
#include <vector>
#include <array>
using namespace std;

class Player {
    private:
        string name;
        int hp;
        int score;
    public:
        Player(string playerName) : name(playerName), hp(3), score(0) {}

        int getHP() {
            return hp;
        }
        void addHP(int val) {
            hp += val;
            return;
        }
        int getScore() {
            return score;
        }
        void addScore(int val) {
            score += val;
            return;
        }
        void printInfo() {
            cout << "====[Statistics]====\n"
            << "Name: " << name << '\n'
            << "Score: " << score << endl;
        }
};

class Game{
    private:
        mt19937 random{random_device{}()};
        uniform_int_distribution<int> intDist{1,6};
        bool isRunning;
        array<array<int,6>,6> board;

    public:
        Game() : isRunning(false) {}

        void initGame(Player& p) {
            isRunning = true;
            p.printInfo();
            for(auto& row : board) {
                for(auto& cell : row) {
                    cell = intDist(random);
                }
            }
            runGame(p);
        }

        void runGame(Player& p) {
            int openedCount = 0;
            while(isRunning) {
                cout << "\n  0 1 2 3 4 5\n";
                for(int r = 0; r < 6; r++) {
                    cout << r << " ";
                    for(int c = 0; c < 6; c++) {
                        if(board[r][c] == 7) cout << board[r][c] << " ";
                        else cout << "? ";
                    }
                    cout << '\n';
                }
                
                if (openedCount == 36) {
                    cout << "You opened every place in the board!\n";
                    isRunning = false;
                    break;
                }

                int r, c;
                cout << "\ntype index(example: '0 5\\n'): ";
                if (!(cin >> r >> c)) {
                    cout << "Invalid input.\n";
                    break;
                }

                if(r < 0 || r > 5 || c < 0 || c > 5) {
                    cout << "Wrong index scope. try again\n";
                    continue;
                }
                if(board[r][c] == 7) {
                    cout << "Already opened. try again\n";
                    continue;
                }

                int val = board[r][c];
                board[r][c] = 7;
                openedCount++;
                cout << "\n▶ you Opened [" << val << "]!\n";

                switch(val) {
                    case 1: p.addScore(1); cout << "score++!\n"; break;
                    case 2: p.addScore(2); cout << "score+=2!\n"; break;
                    case 3: p.addScore(3); cout << "score+=3!\n"; break;
                    case 4: cout << "nothing happened..\n"; break;
                    case 5: p.addScore(-2); p.addHP(-1); cout << "BOOM! score-=2, hp--\n"; break;
                    case 6: p.addHP(1); cout << "HEALED! hp++\n"; break;
                }

                if (p.getHP() <= 0) {
                    cout << "GAME OVER!\n";
                    isRunning = false;
                }
            }
            p.printInfo();
            isRunning = false;
        }
};

int main() {
    string tmp;
    cout << "type playerName: ";
    cin >> tmp;
    Player player(tmp);
    Game game;
    game.initGame(player);
}