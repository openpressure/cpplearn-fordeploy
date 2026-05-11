#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <ctime>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

class RandomGenerator {
private:
    mt19937 engine;

public:
    RandomGenerator()
        : engine(static_cast<unsigned int>(time(nullptr))) {}

    int nextInt(int minValue, int maxValue) {
        try {
            uniform_int_distribution<int> distribution(minValue, maxValue);
            return distribution(engine);
        }
        catch (const exception& error) {
            throw runtime_error(string("Random integer generation failed: ") + error.what());
        }
    }
};

class Operation {
private:
    char symbolValue;

public:
    explicit Operation(char symbol)
        : symbolValue(symbol) {
        if (!isSupported(symbol)) {
            throw invalid_argument("Unsupported operator.");
        }
    }

    int precedence() const {
        if (symbolValue == '*' || symbolValue == '/') {
            return 2;
        }
        return 1;
    }

    double apply(double left, double right) const {
        try {
            if (symbolValue == '+') {
                return left + right;
            }
            if (symbolValue == '-') {
                return left - right;
            }
            if (symbolValue == '*') {
                return left * right;
            }
            if (right == 0.0) {
                throw runtime_error("Division by zero is not allowed.");
            }
            return left / right;
        }
        catch (const exception& error) {
            throw runtime_error(string("Operation failed: ") + error.what());
        }
    }

    static bool isSupported(char symbol) {
        return symbol == '+' || symbol == '-' || symbol == '*' || symbol == '/';
    }
};

class Expression {
private:
    vector<int> numbers;
    vector<char> operators;

public:
    Expression(vector<int> inputNumbers, vector<char> inputOperators)
        : numbers(move(inputNumbers)), operators(move(inputOperators)) {
        if (numbers.size() != 4 || operators.size() != 3) {
            throw invalid_argument("Expression must contain exactly four numbers and three operators.");
        }
    }

    const vector<int>& getNumbers() const {
        return numbers;
    }

    const vector<char>& getOperators() const {
        return operators;
    }

    string toString() const {
        ostringstream output;
        output << numbers[0];
        for (size_t index = 0; index < operators.size(); ++index) {
            output << ' ' << operators[index] << ' ' << numbers[index + 1];
        }
        return output.str();
    }
};

class ExpressionParser {
public:
    Expression parse(const string& text) const {
        try {
            vector<int> numbers;
            vector<char> operators;
            size_t index = 0;
            bool expectNumber = true;

            while (index < text.size()) {
                while (index < text.size() && text[index] == ' ') {
                    ++index;
                }

                if (index >= text.size()) {
                    break;
                }

                if (expectNumber) {
                    int value = readPositiveInteger(text, index);
                    numbers.push_back(value);
                    expectNumber = false;
                }
                else {
                    char symbol = text[index];
                    if (!Operation::isSupported(symbol)) {
                        throw invalid_argument("Only +, -, *, and / operators are allowed.");
                    }
                    operators.push_back(symbol);
                    ++index;
                    expectNumber = true;
                }
            }

            if (expectNumber) {
                throw invalid_argument("The expression cannot end with an operator.");
            }

            return Expression(numbers, operators);
        }
        catch (const exception& error) {
            throw invalid_argument(string("Expression parsing failed: ") + error.what());
        }
    }

private:
    int readPositiveInteger(const string& text, size_t& index) const {
        try {
            if (index >= text.size() || !isdigit(static_cast<unsigned char>(text[index]))) {
                throw invalid_argument("A number was expected.");
            }

            int value = 0;
            while (index < text.size() && isdigit(static_cast<unsigned char>(text[index]))) {
                value = value * 10 + (text[index] - '0');
                ++index;
            }
            return value;
        }
        catch (const exception& error) {
            throw invalid_argument(string("Integer parsing failed: ") + error.what());
        }
    }
};

class ExpressionEvaluator {
public:
    double evaluate(const Expression& expression) const {
        try {
            vector<double> values(expression.getNumbers().begin(), expression.getNumbers().end());
            vector<char> operators = expression.getOperators();

            applyHighPrecedence(values, operators);

            double result = values[0];
            for (size_t index = 0; index < operators.size(); ++index) {
                result = Operation(operators[index]).apply(result, values[index + 1]);
            }

            return result;
        }
        catch (const exception& error) {
            throw runtime_error(string("Expression evaluation failed: ") + error.what());
        }
    }

private:
    void applyHighPrecedence(vector<double>& values, vector<char>& operators) const {
        try {
            size_t index = 0;
            while (index < operators.size()) {
                Operation operation(operators[index]);
                if (operation.precedence() == 2) {
                    values[index] = operation.apply(values[index], values[index + 1]);
                    values.erase(values.begin() + static_cast<long>(index + 1));
                    operators.erase(operators.begin() + static_cast<long>(index));
                }
                else {
                    ++index;
                }
            }
        }
        catch (const exception& error) {
            throw runtime_error(string("High-precedence evaluation failed: ") + error.what());
        }
    }
};

class Challenge {
private:
    array<int, 4> numbers;
    array<char, 3> operators;

public:
    Challenge(array<int, 4> inputNumbers, array<char, 3> inputOperators)
        : numbers(inputNumbers), operators(inputOperators) {}

    const array<int, 4>& getNumbers() const {
        return numbers;
    }

    const array<char, 3>& getOperators() const {
        return operators;
    }

    void print() const {
        try {
            cout << "\nNumbers: ";
            for (int number : numbers) {
                cout << number << ' ';
            }

            cout << "\nOperators: ";
            for (char symbol : operators) {
                cout << symbol << ' ';
            }

            cout << "\nEnter an expression in this exact pattern: number operator number operator number operator number\n";
            cout << "Example: 8 + 3 * 2 - 1\n";
            cout << "> ";
        }
        catch (const exception& error) {
            throw runtime_error(string("Challenge display failed: ") + error.what());
        }
    }
};

class ChallengeFactory {
private:
    RandomGenerator random;

public:
    Challenge create() {
        try {
            array<int, 4> numbers{};
            array<char, 4> candidates{'+', '-', '*', '/'};
            array<char, 3> operators{};

            for (int& number : numbers) {
                number = random.nextInt(1, 9);
            }

            for (char& symbol : operators) {
                symbol = candidates[static_cast<size_t>(random.nextInt(0, 3))];
            }

            return Challenge(numbers, operators);
        }
        catch (const exception& error) {
            throw runtime_error(string("Challenge creation failed: ") + error.what());
        }
    }
};

class ChallengeValidator {
public:
    bool usesProvidedItems(const Expression& expression, const Challenge& challenge) const {
        try {
            map<int, int> expectedNumbers;
            map<int, int> actualNumbers;
            map<char, int> expectedOperators;
            map<char, int> actualOperators;

            for (int number : challenge.getNumbers()) {
                ++expectedNumbers[number];
            }
            for (int number : expression.getNumbers()) {
                ++actualNumbers[number];
            }
            for (char symbol : challenge.getOperators()) {
                ++expectedOperators[symbol];
            }
            for (char symbol : expression.getOperators()) {
                ++actualOperators[symbol];
            }

            return expectedNumbers == actualNumbers && expectedOperators == actualOperators;
        }
        catch (const exception& error) {
            throw runtime_error(string("Challenge validation failed: ") + error.what());
        }
    }
};

class BestExpressionFinder {
private:
    ExpressionEvaluator evaluator;

public:
    pair<double, string> findBest(const Challenge& challenge) const {
        try {
            vector<int> numbers(challenge.getNumbers().begin(), challenge.getNumbers().end());
            vector<char> operators(challenge.getOperators().begin(), challenge.getOperators().end());
            sort(numbers.begin(), numbers.end());
            sort(operators.begin(), operators.end());

            double bestValue = -numeric_limits<double>::infinity();
            string bestExpression;

            do {
                vector<char> operatorPermutation = operators;
                do {
                    Expression expression(numbers, operatorPermutation);
                    double value = evaluator.evaluate(expression);
                    if (value > bestValue) {
                        bestValue = value;
                        bestExpression = expression.toString();
                    }
                } while (next_permutation(operatorPermutation.begin(), operatorPermutation.end()));
            } while (next_permutation(numbers.begin(), numbers.end()));

            return make_pair(bestValue, bestExpression);
        }
        catch (const exception& error) {
            throw runtime_error(string("Best expression search failed: ") + error.what());
        }
    }
};

class ScoreBoard {
private:
    int currentScore = 0;
    int bestScore = 0;

public:
    void resetCurrentScore() {
        try {
            currentScore = 0;
        }
        catch (const exception& error) {
            throw runtime_error(string("Score reset failed: ") + error.what());
        }
    }

    void addPoint() {
        try {
            ++currentScore;
            if (currentScore > bestScore) {
                bestScore = currentScore;
            }
        }
        catch (const exception& error) {
            throw runtime_error(string("Score update failed: ") + error.what());
        }
    }

    void printGameOver() const {
        try {
            cout << "\nGame over.\n";
            cout << "Current score: " << currentScore << '\n';
            cout << "Best score: " << bestScore << "\n\n";
        }
        catch (const exception& error) {
            throw runtime_error(string("Score display failed: ") + error.what());
        }
    }
};

class GameEngine {
private:
    ChallengeFactory challengeFactory;
    ChallengeValidator validator;
    ExpressionParser parser;
    ExpressionEvaluator evaluator;
    BestExpressionFinder bestFinder;
    ScoreBoard& scoreBoard;

public:
    explicit GameEngine(ScoreBoard& board)
        : scoreBoard(board) {}

    void play() {
        try {
            scoreBoard.resetCurrentScore();

            bool running = true;
            while (running) {
                running = playRound();
            }

            scoreBoard.printGameOver();
        }
        catch (const exception& error) {
            cout << "Game error: " << error.what() << '\n';
            scoreBoard.printGameOver();
        }
    }

private:
    Challenge init_game() {
        try {
            return challengeFactory.create();
        }
        catch (const exception& error) {
            throw runtime_error(string("init_game failed: ") + error.what());
        }
    }

    bool playRound() {
        try {
            Challenge challenge = init_game();
            pair<double, string> best = bestFinder.findBest(challenge);

            challenge.print();

            string input;
            getline(cin >> ws, input);

            Expression expression = parser.parse(input);
            if (!validator.usesProvidedItems(expression, challenge)) {
                cout << "You must use each provided number and operator exactly once.\n";
                cout << "Best expression: " << best.second << " = " << formatNumber(best.first) << '\n';
                return false;
            }

            double userValue = evaluator.evaluate(expression);
            if (isEqual(userValue, best.first)) {
                scoreBoard.addPoint();
                cout << "Correct. You made the maximum value: " << formatNumber(userValue) << "\n";
                return true;
            }

            cout << "Incorrect. Your value: " << formatNumber(userValue) << '\n';
            cout << "Best expression: " << best.second << " = " << formatNumber(best.first) << '\n';
            return false;
        }
        catch (const exception& error) {
            cout << "Round error: " << error.what() << '\n';
            return false;
        }
    }

    bool isEqual(double left, double right) const {
        try {
            return fabs(left - right) < 0.000001;
        }
        catch (const exception& error) {
            throw runtime_error(string("Floating-point comparison failed: ") + error.what());
        }
    }

    string formatNumber(double value) const {
        try {
            ostringstream output;
            output << fixed << setprecision(6) << value;
            string text = output.str();
            while (text.size() > 1 && text.back() == '0') {
                text.pop_back();
            }
            if (!text.empty() && text.back() == '.') {
                text.pop_back();
            }
            return text;
        }
        catch (const exception& error) {
            throw runtime_error(string("Number formatting failed: ") + error.what());
        }
    }
};

class CreditView {
public:
    void show() const {
        try {
            cout << "\nMaximum Expression Game\n";
            cout << "Created as an OOP command-line practice project.\n";
            cout << "Goal: arrange the given numbers and operators to make the maximum value.\n\n";
        }
        catch (const exception& error) {
            throw runtime_error(string("Credit display failed: ") + error.what());
        }
    }
};

class MainMenu {
public:
    int prompt() const {
        try {
            int choice = 0;

            cout << "===== Main Menu =====\n";
            cout << "1. Start Game\n";
            cout << "2. Credits\n";
            cout << "3. Exit\n";
            cout << "> ";

            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                throw invalid_argument("Menu input must be a number.");
            }

            if (choice < 1 || choice > 3) {
                throw out_of_range("Menu input must be 1, 2, or 3.");
            }

            return choice;
        }
        catch (const exception& error) {
            cout << "Menu error: " << error.what() << "\n\n";
            return 0;
        }
    }
};

class GameApplication {
private:
    MainMenu menu;
    CreditView credits;
    ScoreBoard scoreBoard;

public:
    void run() {
        try {
            bool running = true;
            while (running) {
                int choice = menu.prompt();

                switch (choice) {
                case 1:
                    GameEngine(scoreBoard).play();
                    break;
                case 2:
                    credits.show();
                    break;
                case 3:
                    cout << "Goodbye.\n";
                    running = false;
                    break;
                default:
                    break;
                }
            }
        }
        catch (const exception& error) {
            cout << "Application error: " << error.what() << '\n';
        }
    }
};

int main() {
    try {
        GameApplication application;
        application.run();
    }
    catch (const exception& error) {
        cout << "Fatal error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
