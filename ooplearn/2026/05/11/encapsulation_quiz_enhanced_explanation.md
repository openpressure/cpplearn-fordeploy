# encapsulation.cpp 심화 OOP 학습 퀴즈 해설지

## 1단계: 클래스와 캡슐화 이해

### 📝 개념 퀴즈 해설
1. **`std::mt19937 engine`이 `private`이어야 하는 이유:**
   외부에서 직접 난수 엔진 상태에 접근하여 조작하면 프로그램 전체 난수의 무결성이 깨지게 됩니다. 캡슐화를 통해 상태를 숨겨야 엔진의 안전한 동작과 무작위성을 보장할 수 있습니다.
2. **`char symbolValue`를 노출하지 않고 `apply()`, `precedence()`를 제공하는 이점:**
   클래스의 내부 데이터를 은닉하고 행동(메서드)만 노출함으로써 데이터의 사용 방법을 통제할 수 있습니다. 수식을 다루는 다른 객체는 문자가 정확히 무엇인지 몰라도 단순히 `apply()`만 호출하여 객체 간의 결합도를 낮출 수 있습니다.
3. **`const vector<int>&` 형태로 반환하는 이유:**
   `vector`를 값으로 반환하면 복사 비용(Overhead)이 발생합니다. 참조(`&`)를 통해 원본 배열을 가리키게 하되 수정하지 못하도록 불변성을 보장하기 위해 `const` 한정자를 사용합니다.

### 💻 실습 과제: Player 클래스 설계 해설
```cpp
#include <iostream>
#include <string>

class Player {
private:
    std::string name;
    int score;

public:
    Player(std::string playerName) : name(playerName), score(0) {}

    void addScore() {
        score++;
    }

    void print() const {
        std::cout << "Name: " << name << ", Score: " << score << std::endl;
    }
};

int main() {
    Player p("Kilo");
    p.addScore();
    p.print();
    return 0;
}
```

## 2단계: 다중 함수 호출 흐름 이해

### 📝 개념 퀴즈 해설
1. **호출 스택 흐름:**
   사용자가 `1`을 입력하면 `MainMenu`에서 이를 파싱하여 이벤트를 발생시킵니다. 이후 `GameEngine`의 게임 시작 함수가 호출되며, 단일 라운드를 진행하기 위해 문제를 생성하는 `ChallengeFactory` 객체의 메서드가 호출됩니다. 이런 식으로 책임이 분배되어 순서대로 위임됩니다.
2. **`play()`와 `playRound()` 책임 분리의 장점:**
   각각의 메서드가 맡은 단위(전체 게임 사이클 vs 하나의 문제)가 명확해져서 코드의 가독성과 유지보수성이 크게 향상됩니다. 라운드 규칙을 수정하더라도 `play()` 루프 자체는 수정할 필요가 없으므로 변경에 유연하게 대응할 수 있습니다.

### 💻 실습 과제: 로직 분리 해설
```cpp
#include <iostream>

void printTitle() {
    std::cout << "--- Number Game ---" << std::endl;
}

int createNumber() {
    return 5;
}

int doubleNumber(int value) {
    return value * 2;
}

void printResult(int original, int result) {
    std::cout << "Original: " << original << ", Doubled: " << result << std::endl;
}

int main() {
    printTitle();
    int num = createNumber();
    int doubled = doubleNumber(num);
    printResult(num, doubled);
    return 0;
}
```

## 3단계: C++ 모던 난수 생성 (`<random>`)

### 📝 개념 퀴즈 해설
1. **`time(nullptr)`나 `std::random_device`를 시드(Seed)로 사용하는 이유:**
   컴퓨터는 난수표를 기반으로 숫자를 생성하므로, 시드 값이 같으면 매번 똑같은 난수 시퀀스가 발생합니다. 매 실행마다 예측 불가능한 다른 시퀀스를 얻으려면, 시간에 따라 변하는 값이나 OS 수준의 무작위 생성 장치인 `std::random_device`로 시드를 설정해야 합니다.
2. **`uniform_int_distribution<int>` 객체가 반드시 필요한 이유:**
   엔진이 만들어내는 원시 난수의 범위는 사용자가 원하는 범위(예: 1~9)와 전혀 다릅니다. 이 난수를 원하는 범위로 확률의 왜곡 없이 균등하게(Uniformly) 맵핑해 주기 위해서 분포 객체를 사용합니다.

### 💻 실습 과제: 난수 생성기 구현 해설
```cpp
#include <iostream>
#include <random>

int main() {
    std::mt19937 engine(std::random_device{}());
    std::uniform_int_distribution<int> numDist(1, 9);
    
    char ops[] = {'+', '-', '*', '/'};
    std::uniform_int_distribution<int> opDist(0, 3);

    std::cout << "Numbers:";
    for (int i = 0; i < 4; ++i) {
        std::cout << " " << numDist(engine);
    }
    std::cout << "\nOperators:";
    for (int i = 0; i < 3; ++i) {
        std::cout << " " << ops[opDist(engine)];
    }
    std::cout << std::endl;
    return 0;
}
```

## 4단계: 순열(Permutation)과 완전 탐색

### 📝 개념 퀴즈 해설
1. **중첩 루프를 사용하는 이유:**
   숫자의 나열 순서(예: `1 2 3`)와 연산자의 나열 순서(예: `+ *`)는 서로 독립적입니다. 가장 큰 결과값을 찾기 위해서는 각 숫자의 배열 경우의 수마다 연산자의 모든 배열 경우의 수를 매칭해봐야 하므로 중첩된 루프가 필요합니다.
2. **`std::sort()`를 생략하면 발생하는 문제:**
   `next_permutation`은 현재의 요소 나열을 사전식 다음 순서로 바꿉니다. 만약 정렬되지 않은 채로 시작하면 시작 순서 이전에 위치하는 순열들은 탐색되지 못하고 루프가 조기 종료되어 모든 경우의 수를 검사할 수 없게 됩니다.

### 💻 실습 과제: 순열 출력 해설
```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<int> numbers = {3, 1, 2};
    std::vector<char> ops = {'+', '*'};

    std::sort(numbers.begin(), numbers.end());
    std::sort(ops.begin(), ops.end());

    do {
        do {
            std::cout << numbers[0] << " " << ops[0] << " " 
                      << numbers[1] << " " << ops[1] << " " 
                      << numbers[2] << std::endl;
        } while (std::next_permutation(ops.begin(), ops.end()));
    } while (std::next_permutation(numbers.begin(), numbers.end()));

    return 0;
}
```

## 5단계: 문자열 파싱 (Parsing)

### 📝 개념 퀴즈 해설
1. **공백(Space) 처리:**
   수식 처리 시 띄어쓰기는 의미를 지니지 않으므로 `std::isspace()`를 활용하여 무시(skip)하거나 삭제하여 파싱 로직에 영향을 주지 않도록 해야 합니다.
2. **`std::stoi`의 역할 및 예외:**
   `std::stoi`는 "42"와 같은 문자열을 정수(int) 42로 변환해 줍니다. 만약 "abc"처럼 숫자로 변환할 수 없는 문자열이 주어지면 `std::invalid_argument` 예외를 던집니다. 정수 허용 범위를 넘어가면 `std::out_of_range`를 던집니다.

### 💻 실습 과제: 토크나이저 구현 해설
```cpp
#include <iostream>
#include <string>
#include <cctype>

void parseString(const std::string& input) {
    std::string token;
    for (char ch : input) {
        if (std::isspace(ch)) {
            if (!token.empty()) {
                std::cout << "Token: " << token << std::endl;
                token.clear();
            }
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(ch))) {
            token += ch;
        } else {
            if (!token.empty()) {
                std::cout << "Token: " << token << std::endl;
                token.clear();
            }
            std::cout << "Token: " << ch << std::endl;
        }
    }
    if (!token.empty()) {
        std::cout << "Token: " << token << std::endl;
    }
}

int main() {
    std::string input = "  42   * 7 ";
    parseString(input);
    return 0;
}
```

## 6단계: 예외 처리 (Exception Handling)

### 📝 개념 퀴즈 해설
1. **예외 처리 부재 시 시스템 레벨의 문제:**
   운영체제(OS)에서 `Division by zero` 하드웨어 인터럽트가 발생하며 프로그램은 치명적인 오류로 간주되어 비정상 강제 종료(Crash/Core Dump)됩니다.
2. **`const` 참조(`const std::exception& e`) 사용 이유:**
   - 첫 번째는 복사 생성자로 인한 성능 낭비(Copy Overhead)를 줄이기 위함입니다.
   - 두 번째는 파생 예외 클래스 객체가 상위 클래스(exception) 값으로 복사되면서 정보가 손실되는 객체 잘림(Object Slicing) 현상을 막고, 다형성(`what()` 등)을 온전히 보존하기 위함입니다.

### 💻 실습 과제: 안전한 나눗셈 해설
```cpp
#include <iostream>
#include <stdexcept>

double divide(double left, double right) {
    if (right == 0.0) {
        throw std::runtime_error("Error: Division by zero is not allowed.");
    }
    return left / right;
}

int main() {
    try {
        std::cout << "10 / 2 = " << divide(10, 2) << std::endl;
        std::cout << "10 / 0 = " << divide(10, 0) << std::endl; // 예외 발생
    } catch (const std::exception& e) {
        std::cout << "Caught Exception: " << e.what() << std::endl;
    }
    return 0;
}
```
