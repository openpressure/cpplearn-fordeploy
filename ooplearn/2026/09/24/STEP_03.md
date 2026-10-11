# STEP 03 — Item을 Rule of Zero로 정리하기

## 학습 목표와 시작 전 확인

- 생성자에서 멤버를 **대입**하지 않고 **초기화**합니다.
- 관찰용 소멸자를 제거해 `Item`이 다시 이동 가능한 타입이 되게 합니다.
- 그 결과를 `static_assert`로 컴파일 시점에 고정합니다.
- STEP 01의 메뉴 테스트가 그대로 통과하는지로 동작이 바뀌지 않았음을 확인합니다.

시작 조건: STEP 01 테스트가 모두 통과하고, STEP 02의 5절 규칙을 정리했어야 합니다.

## 1. 초기화와 대입은 다릅니다

생성자 본문 `{ ... }`이 실행되기 **전에** 모든 멤버는 이미 만들어져 있습니다. 멤버 초기화 목록(`: 멤버(값)`)을 쓰지 않으면 `std::string` 멤버는 먼저 빈 문자열로 만들어지고, 본문의 `name_ = name;`에서 다시 값을 받습니다. 두 단계로 일하는 셈입니다.

```cpp
#include <cassert>
#include <string>

class Account {
public:
    // 본문에서 대입했다면 기본 생성 → 대입의 두 단계였을 것입니다.
    //     Account(const std::string& owner, int balance) {
    //         owner_ = owner;
    //         balance_ = balance < 0 ? 0 : balance;
    //     }

    // 초기화 목록: 처음부터 원하는 값으로 생성
    Account(const std::string& owner, int balance)
        : owner_(owner), balance_(balance < 0 ? 0 : balance) {}

    const std::string& owner() const { return owner_; }
    int balance() const { return balance_; }

private:
    std::string owner_;
    int balance_;
};

int main() {
    Account a("Kim", -5);
    assert(a.owner() == "Kim");
    assert(a.balance() == 0);
}
```

두 생성자의 결과는 같지만 다음 경우에는 초기화 목록만 가능합니다.

- `const` 멤버와 참조 멤버: 만들어진 뒤에는 대입할 수 없습니다.
- 기본 생성자가 없는 멤버: STEP 02의 `Plain`이 `Tracer` 멤버를 초기화 목록으로 만든 이유입니다. `Tracer`에는 `Tracer()`가 없습니다.

`조건 ? 값1 : 값2`(삼항 연산자)는 하나의 **식**이므로 초기화 목록 안에서 검증을 겸할 수 있습니다. 검증이 길어지면 값을 돌려주는 작은 함수로 분리해도 좋습니다.

**초기화 순서**: 멤버는 초기화 목록에 적은 순서가 아니라 **클래스에 선언된 순서**대로 초기화됩니다. 두 순서가 다르면 `-Wall`이 `-Wreorder` 경고를 냅니다. 목록도 선언 순서대로 적는 습관을 들이세요.

## 2. 관찰용 로그는 관찰용 타입에

09/18에서 `Item::~Item()`의 `[소멸]` 출력은 객체 수명을 눈으로 확인하는 데 유용했습니다. 하지만 STEP 02에서 본 것처럼, 소멸자를 선언한 것만으로 `Item`은 `Logged`와 같은 모양이 되어 이동할 수 없게 됩니다. 수명 관찰은 이제 `Tracer`가 맡으므로, 제품 코드인 `Item`에서는 소멸자를 지웁니다.

소멸자를 지워도 `std::string` 멤버는 여전히 자기 메모리를 정리합니다. `Item`이 직접 정리할 자원이 없기 때문입니다.

## 3. 구현 과제

`main.cpp`의 `Item`만 수정합니다.

1. 인자 두 개를 받는 생성자를 멤버 초기화 목록으로 바꿉니다. 음수 가격을 0으로 만드는 기존 정책은 유지합니다.
2. 기본 생성자 `Item():name_(""),price_(0)`도 다시 보세요. `name_("")`는 꼭 필요한가요? 멤버 선언에 기본값을 주는 방법(`int price_ = 0;`)과 비교해 한 가지를 고릅니다.
3. 소멸자를 지웁니다.
4. `Item` 정의 바로 아래에 다음 검사를 추가합니다. **소멸자를 지우기 전에 먼저 추가해** 빌드가 실패하는 것을 확인한 뒤, 소멸자를 지워 통과시키세요.

```cpp
static_assert(std::is_nothrow_move_constructible_v<Item>,
              "Item은 예외 없이 이동할 수 있어야 합니다");
```

`#include <type_traits>`가 필요합니다.

## 4. 생각해 볼 설계 질문 (선택)

코드 변경은 선택입니다. 답은 반드시 적어 주세요.

- 현재 `setName("")`은 허용되고 `Inventory::add`가 빈 이름을 거부합니다. "이름은 비어 있지 않다"는 규칙은 `Item`이 지켜야 할까요, `Inventory`가 지켜야 할까요? 기본 생성자가 빈 이름을 만든다는 점과 함께 생각해 보세요.
- `getName()`은 `string`을 값으로 돌려줍니다. `const string&`로 바꾸면 무엇이 좋아지고, 어떤 사용이 위험해지나요?

## 5. 필수 확인 사례

| 확인 | 기대 결과 |
| --- | --- |
| 소멸자가 남은 상태에서 `static_assert` 추가 | 빌드 실패, 메시지에 추가한 문구가 보임 |
| 소멸자 제거 후 빌드 | 경고 없이 성공 |
| `Item("Stone", -5).getPrice()` | `0` (기존 정책 유지) |
| `Item("Potion", 50)`의 이름과 가격 | `"Potion"`, `50` |
| STEP 01 메뉴 테스트 10개 | 모두 통과 |
| 테스트 실행 중 터미널 출력 | `[소멸]` 줄이 사라짐 |

## 6. 컴파일과 실행

```bash
make -B CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -g"
./.build/main
ASAN_OPTIONS=detect_leaks=0 make sanitize
```

## 7. 제출 및 완료 기준

- 위 사례를 모두 확인했고, 실패했던 `static_assert` 메시지를 기록했습니다.
- 4절 설계 질문 두 개에 답했습니다.

이해 확인 질문:

1. 멤버 초기화 목록을 쓰지 않으면 `std::string` 멤버는 생성자 본문 전에 어떤 상태인가요?
2. `Item`에서 소멸자를 지웠는데도 메모리가 새지 않는 이유는 무엇인가요?
3. 소멸자를 지운 것이 `Inventory`의 `vector<Item>` 동작을 어떻게 바꾸나요? STEP 02의 실험 [3]과 연결해 설명하세요.
