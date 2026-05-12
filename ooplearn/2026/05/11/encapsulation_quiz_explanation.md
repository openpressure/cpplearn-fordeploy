# encapsulation.cpp 단계별 OOP 학습 퀴즈 해설지

## 1단계: 클래스와 캡슐화 이해

### 개념 퀴즈 해설
1. **`RandomGenerator` 클래스에서 `engine`이 `private`인 이유:**
   외부에서 난수 생성 엔진 상태를 무단으로 변경하거나 시드를 재설정하여 난수의 예측 가능성을 높이는 것을 방지하기 위함입니다. 난수 생성이라는 내부 구현 세부 사항을 감추고 일관된 동작을 보장합니다.
2. **`Operation` 클래스가 `symbolValue`를 직접 공개하지 않고 `apply()`와 `precedence()`를 제공하는 이유:**
   객체가 자신의 데이터(`symbolValue`)를 스스로 관리하고 책임을 지도록 하기 위해서입니다. 외부에서 단순히 문자를 가져가서 직접 연산하는 대신, 객체에게 연산을 위임(`apply`)하고 우선순위를 물어보게(`precedence`) 함으로써 캡슐화와 객체지향적 설계를 달성합니다.
3. **`Expression`이 `numbers`와 `operators`를 직접 수정하지 못하게 하고 `const vector<int>&`를 반환하는 이유:**
   객체 내부 상태의 불변성(Immutability)을 보호하기 위해서입니다. 참조(reference)로 반환하되 `const`를 붙임으로써 복사 비용을 줄이면서도 외부에서 벡터를 마음대로 수정하는 것을 막습니다.

### 실습 과제 예시 답안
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
    Player player("Kilo");
    player.addScore();
    player.print();
    return 0;
}
```

## 2단계: 다중 함수 호출 흐름 이해

### 개념 퀴즈 해설
1. **사용자가 `1`을 입력할 때 호출 순서 (예시):**
   `GameApplication::run()` -> 사용자가 메뉴 1번 선택 -> `GameEngine::play()` -> `GameEngine::playRound()` -> `ChallengeFactory::create()` 등 클래스 간 협력 흐름에 따라 순차적으로 호출됩니다.
2. **`GameEngine::play()`와 `GameEngine::playRound()`의 책임 차이:**
   `play()`는 사용자가 게임을 종료할 때까지 계속 라운드를 반복하고 전체 점수 등을 유지하는 거시적인 게임 루프를 담당합니다. 반면 `playRound()`는 단 하나의 게임 라운드(문제 출제, 입력, 채점, 결과 출력)의 흐름만을 책임집니다.
3. **`ChallengeFactory::create()`가 직접 출력까지 하지 않는 이유:**
   단일 책임 원칙(SRP)에 의해 생성(Factory)의 역할과 출력(UI)의 역할이 분리되어야 하기 때문입니다. 출력을 담당하는 함수가 따로 있어야 모델을 재사용하거나 출력 방식을 변경하기 쉽습니다.

### 실습 과제 예시 답안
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

## 3단계: 난수 생성과 출력

### 개념 퀴즈 해설
1. **`mt19937` 역할:**
   메르센 트위스터(Mersenne Twister) 알고리즘을 기반으로 하는 C++ 표준의 고품질 난수 생성기(엔진)입니다.
2. **`uniform_int_distribution<int>`가 필요한 이유:**
   난수 생성 엔진이 만들어낸 원시 난수를 사용자가 원하는 특정 정수 범위 내에서 균등한 확률 분포를 가지도록 매핑(변환)해주기 위해 필요합니다.
3. **`time(nullptr)`를 시드로 사용하는 이유와 한계:**
   실행 시점의 시간을 시드로 사용하여 매 실행마다 다른 난수 수열을 얻기 위해 사용합니다. 하지만 1초 이내에 여러 번 실행되면 같은 시드를 가지게 되므로 `std::random_device`를 사용하는 것이 더 안전합니다.

### 실습 과제 예시 답안
```cpp
#include <iostream>
#include <random>
#include <vector>

int main() {
    std::mt19937 engine(std::random_device{}());
    std::uniform_int_distribution<int> numDist(1, 9);
    
    char opArray[] = {'+', '-', '*', '/'};
    std::uniform_int_distribution<int> opDist(0, 3);

    std::cout << "Numbers:";
    for (int i = 0; i < 4; i++) {
        std::cout << " " << numDist(engine);
    }
    std::cout << std::endl;

    std::cout << "Operators:";
    for (int i = 0; i < 3; i++) {
        std::cout << " " << opArray[opDist(engine)];
    }
    std::cout << std::endl;

    return 0;
}
```

## 4단계: 반복문과 중첩 반복문

### 개념 퀴즈 해설
1. **`ChallengeFactory::create()`의 두 `for`문 역할:**
   첫 번째 `for`문은 지정된 개수만큼 랜덤 숫자를 생성하고, 두 번째 `for`문은 지정된 개수만큼 랜덤 연산자를 생성하는 역할을 합니다.
2. **`BestExpressionFinder::findBest()`의 `do-while` 중첩 이유:**
   숫자의 모든 순열(경우의 수) 각각에 대하여 연산자의 모든 순열을 조합해봐야 가장 큰 결과값을 찾을 수 있기 때문에, 외부 루프(숫자)와 내부 루프(연산자) 형태의 중첩 탐색이 필요합니다.
3. **`next_permutation()` 사용 전 `sort()` 호출 이유:**
   `next_permutation()`은 사전순으로 현재보다 다음으로 큰 순열을 찾기 때문에, 데이터가 오름차순으로 정렬되어 있어야 누락 없이 모든 순열을 탐색할 수 있습니다.

### 실습 과제 예시 답안
```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<int> numbers{1, 2, 3};
    std::vector<char> operators{'+', '*'};

    std::sort(numbers.begin(), numbers.end());
    std::sort(operators.begin(), operators.end());

    do {
        do {
            std::cout << numbers[0] << " " << operators[0] << " " 
                      << numbers[1] << " " << operators[1] << " " 
                      << numbers[2] << std::endl;
        } while (std::next_permutation(operators.begin(), operators.end()));
    } while (std::next_permutation(numbers.begin(), numbers.end()));

    return 0;
}
```

## 5단계: 입력 파싱

### 개념 퀴즈 해설
1. **`expectNumber` 변수의 역할:**
   현재 읽어야 할 대상이 숫자인지 연산자인지를 추적하는 상태(State) 변수입니다.
2. **`size_t& index`를 참조로 받는 이유:**
   문자열을 순차적으로 읽으면서 숫자를 추출한 후, 메인 파싱 루프가 문자열의 어디까지 읽었는지 인덱스를 업데이트하여 이어지는 파싱이 올바른 위치에서 수행되도록 하기 위함입니다.
3. **`isdigit(static_cast<unsigned char>(text[index]))`처럼 캐스팅하는 이유:**
   C/C++ 표준의 `isdigit` 함수는 음수 값을 입력받으면 미정의 동작(Undefined Behavior)을 일으킬 수 있으므로, 문자를 부호 없는 1바이트 정수로 변환하여 안전하게 문자가 숫자인지 판별하기 위해서입니다.

### 실습 과제 예시 답안
```cpp
#include <iostream>
#include <string>
#include <stdexcept>
#include <cctype>

int main() {
    std::string input = "12 + 3";
    std::string leftStr, opStr, rightStr;
    int state = 0; // 0: left, 1: op, 2: right

    for (char ch : input) {
        if (std::isspace(ch)) continue;

        if (std::isdigit(static_cast<unsigned char>(ch))) {
            if (state == 0) leftStr += ch;
            else if (state == 1) { rightStr += ch; state = 2; }
            else if (state == 2) rightStr += ch;
        } else if (ch == '+' || ch == '-' || ch == '*' || ch == '/') {
            if (state == 0 && !leftStr.empty()) {
                opStr += ch;
                state = 1;
            } else {
                throw std::invalid_argument("잘못된 입력 형식입니다.");
            }
        } else {
            throw std::invalid_argument("알 수 없는 문자입니다.");
        }
    }

    if (state != 2 || rightStr.empty()) {
        throw std::invalid_argument("수식이 완전하지 않습니다.");
    }

    std::cout << "Left: " << leftStr << "\nOperator: " << opStr << "\nRight: " << rightStr << std::endl;
    return 0;
}
```

## 6단계: 연산 우선순위 계산

### 개념 퀴즈 해설
1. **`*`와 `/`가 우선순위 2를 반환하는 이유:**
   수학의 사칙연산 규칙에 따라 곱셈과 나눗셈이 덧셈/뺄셈(우선순위 1)보다 먼저 계산되어야 하므로 더 높은 숫자 값을 반환하도록 설계한 것입니다.
2. **`values`와 `operators`를 수정하며 계산하는 이유:**
   연산자와 피연산자를 차례대로 적용하여 수식을 줄여나가는(Reduction) 방식을 사용하기 때문입니다. 계산이 완료된 부분은 배열에서 삭제하여 최종적으로 값이 하나만 남도록 합니다.
3. **`erase()` 이후 인덱스를 증가시키지 않는 이유:**
   `erase()`를 호출하면 뒤에 있는 원소들이 앞으로 당겨지기 때문에, 현재 인덱스를 가리키는 위치에 새로운 원소가 오게 됩니다. 따라서 다음 원소를 검사하기 위해 인덱스를 굳이 증가시킬 필요가 없습니다.

### 실습 과제 예시 답안
```cpp
#include <iostream>
#include <vector>

void processMultiplication(std::vector<int>& nums, std::vector<char>& ops) {
    for (size_t i = 0; i < ops.size(); ) {
        if (ops[i] == '*') {
            nums[i] = nums[i] * nums[i + 1];
            nums.erase(nums.begin() + i + 1);
            ops.erase(ops.begin() + i);
        } else {
            i++;
        }
    }
}

void processAddition(std::vector<int>& nums, std::vector<char>& ops) {
    for (size_t i = 0; i < ops.size(); ) {
        if (ops[i] == '+') {
            nums[i] = nums[i] + nums[i + 1];
            nums.erase(nums.begin() + i + 1);
            ops.erase(ops.begin() + i);
        } else {
            i++;
        }
    }
}

int main() {
    std::vector<int> nums = {2, 3, 4};
    std::vector<char> ops = {'+', '*'};

    processMultiplication(nums, ops);
    processAddition(nums, ops);

    std::cout << "결과: " << nums[0] << std::endl; // 출력: 14
    return 0;
}
```

## 7단계: 예외 처리

### 개념 퀴즈 해설
1. **0으로 나누기 예방:**
   나눗셈 기호(`/`)의 연산을 수행하기 전에 우항(`b`)이 `0`인지 확인하고, `0`이라면 예외를 발생시켜 연산이 실행되지 않도록 막습니다.
2. **`catch (const exception& error)`로 받는 이유:**
   객체 복사 비용을 줄이고 객체 잘림(Object Slicing) 현상을 방지하며, `exception` 클래스를 상속받은 다양한 하위 예외들을 다형성을 이용해 한 번에 포착하기 위함입니다.
3. **예외를 감싸서 던지는 이유:**
   저수준에서 발생한 예외를 그대로 노출하지 않고, 현재 컨텍스트에 맞게 좀 더 의미가 분명한 고수준의 예외 타입이나 상세 메시지로 변환하여 상위 호출자에게 전달하기 위해서입니다.

### 실습 과제 예시 답안
```cpp
#include <iostream>
#include <stdexcept>

double divide(double left, double right) {
    if (right == 0.0) {
        throw std::runtime_error("0으로 나눌 수 없습니다.");
    }
    return left / right;
}

int main() {
    try {
        std::cout << "10 / 2 = " << divide(10, 2) << std::endl;
        std::cout << "10 / 0 = " << divide(10, 0) << std::endl; // 여기서 예외 발생
    } catch (const std::exception& e) {
        std::cout << "오류 발생: " << e.what() << std::endl;
    }
    return 0;
}
```
