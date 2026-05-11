#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace std;

class Operation {
public:
    virtual ~Operation() = default;

    virtual double calculate(double left, double right) const = 0;
    virtual string symbol() const = 0;
};

class AddOperation : public Operation {
public:
    double calculate(double left, double right) const override {
        return left + right;
    }

    string symbol() const override {
        return "+";
    }
};

class SubtractOperation : public Operation {
public:
    double calculate(double left, double right) const override {
        return left - right;
    }

    string symbol() const override {
        return "-";
    }
};

class MultiplyOperation : public Operation {
public:
    double calculate(double left, double right) const override {
        return left * right;
    }

    string symbol() const override {
        return "*";
    }
};

class DivideOperation : public Operation {
public:
    double calculate(double left, double right) const override {
        if (right == 0) {
            throw runtime_error("0으로 나눌 수 없습니다.");
        }

        return left / right;
    }

    string symbol() const override {
        return "/";
    }
};

class Calculator {
public:
    double run(const Operation& operation, double left, double right) const {
        return operation.calculate(left, right);
    }
};

unique_ptr<Operation> createOperation(char op) {
    if (op == '+') {
        return make_unique<AddOperation>();
    }
    if (op == '-') {
        return make_unique<SubtractOperation>();
    }
    if (op == '*') {
        return make_unique<MultiplyOperation>();
    }
    if (op == '/') {
        return make_unique<DivideOperation>();
    }

    throw invalid_argument("지원하지 않는 연산자입니다.");
}

int main() {
    Calculator calculator;

    double left;
    double right;
    char op;

    cout << "계산식을 입력하세요. 예: 10 + 3\n";
    cout << "> ";

    cin >> left >> op >> right;

    try {
        unique_ptr<Operation> operation = createOperation(op);
        double result = calculator.run(*operation, left, right);

        cout << left << ' ' << operation->symbol() << ' ' << right
             << " = " << result << '\n';
    }
    catch (const exception& e) {
        cout << "오류: " << e.what() << '\n';
    }

    return 0;
}
