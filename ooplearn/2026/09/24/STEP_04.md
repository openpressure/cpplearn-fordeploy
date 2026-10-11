# STEP 04 — Inventory의 복사·이동 정책 정하기

## 학습 목표와 시작 전 확인

- `= delete`가 **안전을 위해 반드시 필요한 경우**와 **설계상 선택한 정책**을 구분합니다.
- `Inventory`를 Rule of Zero로 만들고, 복사본이 원본과 독립적인지 테스트로 확인합니다.
- 이동된 뒤의 객체를 어떻게 다뤄야 하는지 정리합니다.

시작 조건: STEP 03을 마쳐 `Item`에 소멸자가 없고, STEP 01 테스트가 통과해야 합니다.

## 1. 09/18 STEP 03 때와 무엇이 달라졌나요?

09/18 STEP 03의 `Inventory`는 `new[]`로 만든 배열을 직접 소유했습니다. 그때 컴파일러가 만든 복사 생성자는 **포인터 값만** 복사하므로, 두 가방이 같은 배열을 가리키다가 둘 다 `delete[]`하는 이중 해제가 생길 수 있었습니다. 그래서 복사·이동 금지는 **안전을 위한 필수 조치**였습니다.

지금은 `vector<Item>`이 원소를 소유합니다. `vector`의 복사는 원소를 하나씩 복사해 **독립된 새 저장 공간**을 만들고, 이동은 저장 공간의 소유권을 넘깁니다. 멤버가 모두 스스로 올바르게 복사·이동하므로, 네 개의 `= delete`는 이제 필수가 아니라 **"이 가방은 복사하지 않겠다"는 정책**입니다.

## 2. 작은 완성 예제

```cpp
#include <cassert>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// 특수 멤버 함수를 선언하지 않았습니다 — Rule of Zero
class Playlist {
public:
    void add(const std::string& title) { titles_.push_back(title); }
    int size() const { return static_cast<int>(titles_.size()); }
    const std::string& at(int index) const { return titles_.at(static_cast<size_t>(index)); }

private:
    std::vector<std::string> titles_;
};

static_assert(std::is_copy_constructible_v<Playlist>);
static_assert(std::is_nothrow_move_constructible_v<Playlist>);

int main() {
    Playlist original;
    original.add("Intro");

    Playlist copied = original;        // 복사 생성: 독립된 저장 공간
    copied.add("Outro");
    assert(original.size() == 1);      // 원본은 영향을 받지 않습니다
    assert(copied.size() == 2);

    Playlist assigned;
    assigned.add("Old");
    assigned = original;               // 복사 대입: 기존 내용은 교체됩니다
    assert(assigned.size() == 1);
    assert(assigned.at(0) == "Intro");

    Playlist moved = std::move(copied); // 이동 생성: 저장 공간을 넘겨받습니다
    assert(moved.size() == 2);
    copied = original;                  // 이동된 객체는 다시 대입한 뒤 사용합니다
    assert(copied.size() == 1);
}
```

이동된 뒤의 `copied`를 곧바로 `size()`로 검사하지 않은 점에 주목하세요. 이동된 `std::vector`는 대부분의 구현에서 비어 있지만, 이동 후 상태는 그 타입이 문서로 약속하지 않는 한 **유효하지만 미지정**으로 다루는 것이 안전합니다. 다시 대입하거나 소멸시키는 것만 믿으세요.

## 3. 정책 결정: 이 가방은 복사되어야 하나요?

| 선택 | 의미 | 어울리는 상황 |
| --- | --- | --- |
| A. 복사·이동 모두 허용 (Rule of Zero) | 가방은 값처럼 다뤄집니다 | 저장 슬롯, 되돌리기용 스냅숏, 거래 전 미리보기 |
| B. 이동만 허용 | 가방은 하나뿐이고 주인만 바뀝니다 | 플레이어마다 유일한 가방을 넘겨주는 구조 |
| C. 복사·이동 모두 금지 (현재) | 가방은 만들어진 곳에 고정됩니다 | 파일 핸들·뮤텍스처럼 옮길 수 없는 자원을 가진 경우 |

이번 실습에서는 **A를 구현**하고, B·C는 7절 질문으로 비교합니다.

## 4. 구현 과제

1. `Inventory`의 복사·이동 관련 네 선언을 지웁니다. 소멸자도 선언하지 않습니다.
2. `Inventory` 정의 아래에 다음 검사를 추가합니다.

```cpp
static_assert(std::is_copy_constructible_v<Inventory>);
static_assert(std::is_copy_assignable_v<Inventory>);
static_assert(std::is_nothrow_move_constructible_v<Inventory>);
```

3. `void testInventoryCopy()`를 작성해 5절 사례를 확인하고, `main`의 테스트 실행 흐름에 추가합니다.

## 5. 필수 확인 사례

| # | 시나리오 | 기대 결과 |
| --- | --- | --- |
| 1 | 아이템 2개가 든 가방을 복사한 뒤, 복사본에서 1개 삭제 | 원본 개수 2, 복사본 개수 1 |
| 2 | 복사본에 아이템 추가 | 원본 개수와 내용 변화 없음 |
| 3 | 복사본의 `get(0)` 주소와 원본의 `get(0)` 주소 비교 | 서로 다름 (같은 `Item`을 공유하지 않음) |
| 4 | 아이템이 든 가방 `b`에 다른 가방 `a`를 복사 대입 | `b`의 기존 내용은 사라지고 `a`와 같은 내용 |
| 5 | 가방을 `std::move`로 새 가방에 이동 생성 | 새 가방이 원래 아이템을 순서대로 가짐 |
| 6 | 5번의 이동된 가방에 다른 가방을 대입한 뒤 사용 | 대입된 내용으로 정상 동작 |
| 7 | 복사본의 최대 개수 | 원본과 같은 3 |
| 8 | STEP 01 메뉴 테스트 | 모두 통과 |

## 6. 관찰 과제

`Inventory()` 생성자는 `[가방 생성]`을 출력합니다. 사례 1에서 가방을 복사할 때 이 줄이 한 번 더 나오나요? 나오지 않는다면 복사본은 어떤 생성자로 만들어진 것인가요?

## 7. 컴파일과 실행

```bash
make -B CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -g"
./.build/main
ASAN_OPTIONS=detect_leaks=0 make sanitize
```

## 8. 제출 및 완료 기준

- 5절 8개 사례와 세 `static_assert`가 모두 통과하고, 경고 없이 빌드됩니다.
- 6절 관찰 결과를 설명했습니다.
- README 진행 기록의 모든 항목을 체크하고, 각 단계의 설계 이유를 한두 문장씩 적었습니다.

이해 확인 질문:

1. 09/18 STEP 03에서는 복사 금지가 필수였지만 지금은 정책인 이유는 무엇인가요?
2. `capacity_`를 `const size_t`로 바꾸면 세 `static_assert` 중 어느 것이 실패하나요? 이유는 무엇인가요?
3. 3절의 B(이동만 허용)를 구현하려면 어떤 선언이 필요하고, 그때 STEP 02의 어느 규칙이 적용되나요?
4. 이동된 가방을 다시 대입하기 전에 `getSize()`로 검사하는 테스트를 쓰지 않은 이유는 무엇인가요?
