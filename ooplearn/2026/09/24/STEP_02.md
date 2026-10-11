# STEP 02 — 특수 멤버 함수 관찰하기

## 학습 목표와 시작 전 확인

- 여섯 가지 특수 멤버 함수가 **언제 호출되는지** 출력으로 확인합니다.
- 소멸자를 직접 선언하면 컴파일러가 이동 생성자를 만들어 주지 않는다는 사실을 눈으로 확인합니다.
- `vector`가 공간을 늘릴 때 원소를 복사하는지 이동하는지가 무엇으로 결정되는지 확인합니다.

이번 단계는 **관찰 전용**입니다. `main.cpp`의 `Item`·`Inventory`는 고치지 않고, 별도 파일 `special_members.cpp`에서 실험합니다. STEP 01의 관찰 과제 2번(`[소멸]` 횟수)을 적어 두었는지 확인하세요.

## 1. 여섯 가지 특수 멤버 함수

| 함수 | 모양 | 호출되는 대표 상황 |
| --- | --- | --- |
| 기본 생성자 | `T()` | `T a;` |
| 복사 생성자 | `T(const T&)` | `T b = a;`, 값으로 인자 전달, `push_back(a)` |
| 이동 생성자 | `T(T&&)` | `T c = std::move(a);`, 임시 객체로 초기화 |
| 복사 대입 | `T& operator=(const T&)` | 이미 있는 `b`에 `b = a;` |
| 이동 대입 | `T& operator=(T&&)` | 이미 있는 `b`에 `b = std::move(a);`, `b = T(...);` |
| 소멸자 | `~T()` | 수명이 끝날 때 |

생성자와 대입의 차이는 **왼쪽 객체가 이미 존재하는가**입니다. `T b = a;`는 `=` 기호가 있어도 새 객체를 만드는 초기화이므로 복사 생성자가 호출됩니다.

`std::move(a)`는 아무것도 옮기지 않습니다. `a`를 "옮겨 가도 되는 값"으로 표시해 이동 생성자·이동 대입이 선택되게 할 뿐입니다. 이동된 뒤의 `a`는 **유효하지만 값은 정해지지 않은 상태**이므로, 다시 대입하거나 소멸시키는 것 외에는 값에 기대지 마세요.

## 2. 작은 완성 예제

`special_members.cpp`로 저장합니다. **실행하기 전에** 3절의 예측표를 먼저 채우세요.

```cpp
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// 호출될 때마다 이름을 출력하는 관찰용 타입입니다.
class Tracer {
public:
    explicit Tracer(const std::string& tag) : tag_(tag) { std::cout << "  ctor(" << tag_ << ")\n"; }
    Tracer(const Tracer& other) : tag_(other.tag_) { std::cout << "  copy(" << tag_ << ")\n"; }
    Tracer(Tracer&& other) noexcept : tag_(std::move(other.tag_)) { std::cout << "  move(" << tag_ << ")\n"; }
    Tracer& operator=(const Tracer& other) {
        tag_ = other.tag_;
        std::cout << "  copy=(" << tag_ << ")\n";
        return *this;
    }
    Tracer& operator=(Tracer&& other) noexcept {
        tag_ = std::move(other.tag_);
        std::cout << "  move=(" << tag_ << ")\n";
        return *this;
    }
    ~Tracer() { std::cout << "  dtor(" << tag_ << ")\n"; }

private:
    std::string tag_;
};

// 특수 멤버 함수를 하나도 선언하지 않은 클래스
class Plain {
public:
    explicit Plain(const std::string& tag) : tracer_(tag) {}

private:
    Tracer tracer_;
};

// 소멸자만 선언한 클래스 — 09/18의 Item과 같은 모양입니다.
class Logged {
public:
    explicit Logged(const std::string& tag) : tracer_(tag) {}
    ~Logged() {}

private:
    Tracer tracer_;
};

void experimentBasics() {
    std::cout << "[1] 기본 동작\n";
    Tracer a("A");
    Tracer b = a;
    Tracer c = std::move(a);
    b = c;
    c = Tracer("T");
    std::cout << "  -- 블록 끝 --\n";
}

void experimentMembers() {
    std::cout << "[2] Plain과 Logged의 이동\n";
    Plain p1("P");
    Plain p2 = std::move(p1);
    Logged l1("L");
    Logged l2 = std::move(l1);
    std::cout << "  -- 블록 끝 --\n";
}

void experimentVector() {
    std::cout << "[3] vector가 공간을 늘릴 때\n";
    std::vector<Tracer> items;
    items.push_back(Tracer("X"));
    std::cout << "  -- 두 번째 push_back --\n";
    items.push_back(Tracer("Y"));
    std::cout << "  -- 블록 끝 --\n";
}

// 컴파일 시점 검사: 조건이 거짓이면 빌드가 실패합니다.
static_assert(std::is_nothrow_move_constructible_v<Plain>, "Plain은 예외 없이 이동됩니다");
static_assert(!std::is_nothrow_move_constructible_v<Logged>, "Logged는 이동 대신 복사됩니다");

int main() {
    experimentBasics();
    experimentMembers();
    experimentVector();
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow special_members.cpp -o .build/special_members
./.build/special_members
```

`std::is_nothrow_move_constructible_v<T>`는 "`T`를 `std::move`로 새로 만들 때 예외가 나지 않음이 보장되는가"를 컴파일 시점에 알려 줍니다. `static_assert`는 그 결과가 거짓이면 빌드를 멈춥니다.

## 3. 먼저 예측하고, 실행 후 비교하기

실행 전에 각 실험의 출력 순서를 예측해 적고, 실행 결과와 다른 줄을 표시하세요.

| 실험 | 예측한 출력 | 실제 출력 | 다른 점과 이유 |
| --- | --- | --- | --- |
| [1] 기본 동작 | | | |
| [2] Plain / Logged | | | |
| [3] vector | | | |

예측할 때 확인할 점:

- [1]에서 블록이 끝날 때 `dtor`는 어떤 순서로 몇 번 나오나요? 이동된 뒤의 `a`와 임시 객체 `Tracer("T")`의 `dtor`에는 어떤 이름이 찍히나요? (이동된 `std::string`은 보통 비어 있지만, 표준이 보장하는 값은 아닙니다.)
- [2]에서 `Plain p2 = std::move(p1);`과 `Logged l2 = std::move(l1);`은 각각 `move`와 `copy` 중 무엇을 출력하나요?
- [3]에서 두 번째 `push_back` 때 이미 들어 있던 `X`는 어떻게 새 공간으로 옮겨지나요? 같은 시점의 `copy`/`move` 순서는 표준 라이브러리 구현마다 다를 수 있으므로, **복사가 있었는지 이동만 있었는지**에 집중하세요.

## 4. 직접 바꿔 보는 실험

각 변경 후 다시 빌드·실행하고, 결과가 어떻게 달라졌는지 한 줄씩 기록합니다. 한 번에 하나만 바꾸고, 기록한 뒤에는 원래대로 되돌립니다.

1. `Tracer`의 이동 생성자에서 `noexcept`를 지웁니다. 먼저 빌드가 실패할 텐데, 어느 `static_assert`가 왜 실패했는지 기록하세요. 그 줄만 잠시 주석 처리하고 실행하면 [3]의 `X`는 이제 어떻게 옮겨지나요?
2. `Logged`에 `Logged(Logged&&) = default;`를 추가합니다. [2]의 결과와 두 번째 `static_assert`는 어떻게 되나요? (빌드 오류 메시지를 그대로 옮겨 적으세요.)
3. 2번 상태에서 `Logged l3 = l2;` 한 줄을 [2]에 추가합니다. 어떤 오류가 나오나요? 이동 생성자를 직접 선언하면 복사 생성자는 어떻게 되는지 확인하는 실험입니다.
4. `experimentVector`의 첫 `push_back` 전에 `items.reserve(2);`를 넣습니다. 두 번째 `push_back` 때 `X`에 관한 줄이 사라지는 이유는 무엇인가요?

## 5. 관찰에서 규칙으로

실험을 마친 뒤 다음 규칙을 본인 말로 정리합니다.

- 소멸자·복사 연산·이동 연산 중 하나를 직접 선언하면, 컴파일러는 **이동 연산을 자동으로 만들지 않습니다**. 이동이 필요한 자리에서는 복사가 대신 쓰입니다.
- 이동 연산을 직접 선언하면, 복사 연산은 **삭제된 것으로** 취급됩니다.
- 원소를 복사할 수 있는 타입이라면, `vector`는 이동 생성자가 `noexcept`일 때만 공간을 늘리면서 원소를 이동합니다. 그렇지 않으면 중간에 예외가 나도 원래 내용을 지킬 수 있도록 복사합니다. (복사가 불가능한 이동 전용 타입은 `noexcept`가 없어도 이동하지만, 그때는 예외 안전 보장이 약해집니다.)
- 그래서 가장 단순한 선택은 **아무것도 선언하지 않는 것**(Rule of Zero)입니다. 멤버들이 각자 복사·이동·정리를 올바르게 하면 컴파일러가 만든 함수도 올바릅니다.

## 6. 09/18 코드에 적용해 보기 (코드 수정 없이 답만)

1. `Item`은 `Plain`과 `Logged` 중 어느 쪽과 같은 모양인가요?
2. STEP 01에서 센 `[소멸]` 횟수를 [3] 실험 결과로 설명해 보세요. 세 번 `add`하는 동안 `vector`의 공간은 몇 번 늘어났을 것 같나요?
3. `Item`의 소멸자는 무엇을 위해 추가했었나요? 그 목적을 지금은 `Tracer` 같은 관찰용 타입이 대신할 수 있을까요?

## 7. 제출 및 완료 기준

- `special_members.cpp`가 경고 없이 빌드되고 두 `static_assert`가 통과합니다.
- 3절 예측표와 4절 네 가지 실험 기록을 작성했습니다.
- 5절 규칙과 6절 답을 본인 말로 적었습니다.

이해 확인 질문:

1. `T b = a;`와 `b = a;`는 각각 어떤 특수 멤버 함수를 호출하나요?
2. `std::move`는 무엇을 하고, 무엇을 하지 않나요?
3. 이동 생성자에 `noexcept`를 붙이는 것이 `vector`의 성능과 관련된 이유는 무엇인가요?
