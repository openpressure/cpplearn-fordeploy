#include <iostream>
#include <string>
#include <vector>
using namespace std;

class ttt{
    private:
    bool isRunning;
    char winner;
    int whoIsPlaying;
    string p1,p2;
    vector<vector<char>> board;

    public:
    ttt():isRunning(false), winner(' '), whoIsPlaying(1), board(3,vector<char>(3,' ')){
        cout << "Select player name 1[string]: ";
        getline(cin,p1);
        cout << "Select player name 2[string]: ";
        getline(cin,p2);
    }
    void init() {
        isRunning = true;
        game();
    }

    void render() {
        cout << "\n";
        cout << "Current turn: "
             << (whoIsPlaying == 1 ? p1 : p2)
             << " [" << (whoIsPlaying == 1 ? 'O' : 'X') << "]\n\n";

        cout << "    1   2   3\n";
        for (int i = 0; i < 3; i++) {
            cout << " " << i + 1 << "  ";
            for (int j = 0; j < 3; j++) {
                cout << board[i][j];
                if (j < 2) {
                    cout << " | ";
                }
            }
            cout << "\n";
            if (i < 2) {
                cout << "   ---+---+---\n";
            }
        }
        cout << "\n";
    }

    int checkWinner() {
        for (int i = 0; i < 3; i++) {
            if (board[i][0] != ' ' && board[i][0] == board[i][1] && board[i][1] == board[i][2]) {
                winner = board[i][0];
                return winner == 'O' ? 1 : 2;
            }

            if (board[0][i] != ' ' && board[0][i] == board[1][i] && board[1][i] == board[2][i]) {
                winner = board[0][i];
                return winner == 'O' ? 1 : 2;
            }
        }

        if (board[0][0] != ' ' && board[0][0] == board[1][1] && board[1][1] == board[2][2]) {
            winner = board[0][0];
            return winner == 'O' ? 1 : 2;
        }

        if (board[0][2] != ' ' && board[0][2] == board[1][1] && board[1][1] == board[2][0]) {
            winner = board[0][2];
            return winner == 'O' ? 1 : 2;
        }

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == ' ') {
                    return 0;
                }
            }
        }

        winner = 'D';
        return 3;
    }

    void end() {
        render();

        if (winner == 'O') {
            cout << "Game over! Winner: " << p1 << " [O]\n";
        } else if (winner == 'X') {
            cout << "Game over! Winner: " << p2 << " [X]\n";
        } else {
            cout << "Game over! Draw.\n";
        }
    }

    int game() {
        while (isRunning) {
            int row, col;
            char mark = whoIsPlaying == 1 ? 'O' : 'X';

            render();

            cout << "Enter row and column [1-3 1-3]: ";
            cin >> row >> col;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input. Please enter two numbers.\n";
                continue;
            }

            if (row < 1 || row > 3 || col < 1 || col > 3) {
                cout << "Invalid position. Row and column must be 1 to 3.\n";
                continue;
            }

            row--;
            col--;

            if (board[row][col] != ' ') {
                cout << "That position is already taken.\n";
                continue;
            }

            board[row][col] = mark;

            int result = checkWinner();
            if (result != 0) {
                isRunning = false;
                end();
                return result;
            }

            whoIsPlaying = whoIsPlaying == 1 ? 2 : 1;
        }

        return 0;
    }
};

int main() {
    cout << "======[TTT]======\n";
    ttt game;
    game.init();

    return 0;
}
