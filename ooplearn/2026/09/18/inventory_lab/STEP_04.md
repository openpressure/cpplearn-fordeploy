# STEP 04 — 가방에 아이템 추가·조회·삭제하기

## 학습 목표와 시작 전 확인

STEP 03에서 확보한 배열 3칸을 실제 가방으로 사용합니다. 이번에는 **사용 중인 구간을 관리하고, 잘못된 요청을 거부하면서 상태를 유지하는 것**이 목표입니다.

구현 파일은 기존 `../test.cpp`입니다. `Item`과 `Inventory`를 이어서 사용하세요. 입력 메뉴, 용량 증가, 스마트 포인터·vector 전환은 이후 단계입니다.

STEP 03 검토에서 생성·소멸과 getter는 정상 동작했지만, 복사·이동 금지 선언이 빠져 있었습니다. 먼저 `Inventory`의 public 영역에 다음 네 선언을 추가하세요.

```cpp
Inventory(const Inventory&) = delete;
Inventory& operator=(const Inventory&) = delete;
Inventory(Inventory&&) = delete;
Inventory& operator=(Inventory&&) = delete;
```

이 선언은 `Inventory`의 복사·이동을 막습니다. 아래에서 필요한 **Item의 값 복사까지 막는 것은 아닙니다.** STEP 03의 설명 질문도 함께 마무리하세요.

## 1. 사용 중인 구간을 먼저 생각하세요

항상 지켜야 할 규칙은 다음과 같습니다.

```text
0 <= size_ <= capacity_
capacity_ = 3
사용 중인 슬롯: [0, size_)
미사용 슬롯:    [size_, capacity_)
```

`[0, size_)`는 0 이상, size_ 미만인 인덱스 구간입니다. 예를 들어 아이템 2개를 넣었다면 다음과 같습니다.

```text
인덱스       0          1          2
items_   [Potion]    [Sword]    [빈 Item]
size_ = 2, capacity_ = 3
```

배열 원소 3개는 모두 살아 있습니다. 다만 가방의 실제 내용은 앞의 2개뿐입니다. 조회·삭제의 유효 범위도 `capacity_`가 아니라 `size_`로 판단합니다.

## 2. 추가할 공개 인터페이스

기존 생성자·소멸자·getter를 유지하고 다음 함수를 추가하세요. 본문은 직접 작성합니다.

```cpp
bool add(const Item& item);
const Item* get(int index) const;
bool remove(int index);
```

이번 단계에서 **index는 모두 0부터 시작**합니다. 화면에 1부터 번호를 보여주고 입력받는 작업은 STEP 05에서 합니다. 여기서는 번호를 1씩 빼지 않습니다.

| 함수 | 정상 요청 | 거부할 요청 |
| --- | --- | --- |
| `add` | 끝에 값 복사, 개수 1 증가, true | 빈 이름 또는 가득 찬 가방이면 false |
| `get` | 해당 Item을 읽을 수 있는 포인터 | 음수 또는 index >= size_이면 nullptr |
| `remove` | 해당 항목 제거, 순서 유지, 개수 1 감소, true | 음수 또는 index >= size_이면 false |

위 입력 검증으로 거부하는 요청은 개수와 기존 아이템 내용을 바꾸면 안 됩니다. 이번 과제는 정상적인 메모리 할당·문자열 복사가 가능한 실행 흐름을 다룹니다. 복사 중 예외가 발생할 때의 강한 상태 보장은 별도 심화 주제입니다.

## 3. add — 참조로 전달받고, 가방에는 값으로 저장하기

`const Item& item`은 호출자가 가진 객체에 읽기 전용으로 접근합니다. 매개변수를 받는 순간 Item 복사본을 만드는 것은 아닙니다.

하지만 가방에 보관할 때는 **기존 배열 원소에 Item 값을 복사 대입**합니다. 호출자의 주소를 저장하는 방식이 아닙니다.

```cpp
Item original("Potion", 50);
Item saved;
saved = original; // 이름과 가격을 복사합니다.

original.setPrice(80);
assert(saved.getPrice() == 50);
```

현재 Item은 문자열과 정수 멤버를 가지므로 기본 복사 대입으로 값을 복사할 수 있습니다. 배열을 소유하는 포인터를 가진 Inventory의 기본 복사 문제와 구분하세요.

구현 순서 힌트:

1. 이름이 빈 문자열인지, 이미 가득 찼는지 먼저 검사합니다.
2. 다음 빈 슬롯의 인덱스는 현재 `size_`입니다.
3. 그 슬롯에 값을 복사한 뒤 개수를 늘립니다.

이름 중복은 허용합니다. 가격 0도 허용합니다. 빈 이름은 정확히 `""`를 뜻하며, 공백 제거 기능은 이번 범위에 없습니다. `add` 안에서 새 배열을 만들거나 기존 배열을 해제하지 않습니다.

## 4. get — 소유권 없이 읽기만 허용하기

`const Item*`는 **가리키는 Item을 이 포인터를 통해 변경할 수 없다**는 뜻입니다. 포인터 변수에 다른 주소를 대입하는 것까지 막지는 않습니다.

```cpp
const Inventory& view = bag; // 기존 bag에 대한 읽기 전용 참조
const Item* found = view.get(0);

if (found != nullptr) {
    std::cout << found->getName() << '\n';
    // found->setPrice(100); // 허용하지 않습니다.
}
```

이 예시는 `bag`에 아이템을 추가한 뒤 사용할 수 있습니다. 반환한 포인터는 가방 내부 원소를 잠시 관찰하기 위한 것입니다. 호출자가 `delete found`를 해서는 안 됩니다.

구현 힌트:

- 유효 범위를 확인한 다음에만 배열에 접근합니다.
- `&items_[index]`는 해당 원소의 주소입니다.
- 아직 살아 있는 배열 슬롯이라도 `index >= size_`이면 가방의 내용이 아니므로 nullptr를 반환합니다.

삭제하면 같은 슬롯에 다른 아이템이 들어올 수 있습니다. 이번 실습에서는 가방을 변경한 뒤 포인터를 다시 조회하세요. 가방이 소멸하면 내부 배열도 해제되므로 기존 포인터를 사용하면 안 됩니다.

## 5. remove — 원소를 해제하는 것이 아니라 내용을 옮깁니다

세 아이템에서 인덱스 1을 삭제하는 예입니다.

```text
삭제 전: [Potion] [Sword] [Stone]   size_ = 3
앞으로 복사:       ←─────┘
삭제 후: [Potion] [Stone] [빈 Item] size_ = 2
```

구현 순서 힌트:

1. 잘못된 인덱스면 즉시 false를 반환합니다.
2. 삭제 위치 다음부터 마지막 사용 원소까지 왼쪽으로 한 칸씩 복사합니다. 목적지 인덱스 i에 대해 원본 i + 1이 기존 `size_` 미만이어야 합니다.
3. 사용 개수를 1 줄입니다.
4. 이제 사용 구간 밖이 된 마지막 슬롯에 `Item()`을 대입하여 이름과 가격을 기본값으로 되돌립니다.
5. true를 반환합니다.

**배열 원소에 delete를 호출하거나 소멸자를 직접 호출하지 마세요.** 배열의 저장 공간과 원소들의 수명은 그대로 유지하고, 값과 사용 개수만 바꿉니다. 용량도 계속 3입니다.

`items_[...] = Item();`에서는 임시 Item이 만들어지고 대입 후 소멸합니다. 따라서 삭제 도중 빈 이름의 `[소멸]` 로그가 나와도 배열 슬롯 자체를 해제했다는 뜻은 아닙니다. `bag.add(Item("Potion", 50))`처럼 임시 객체를 전달해도 문장 끝에서 그 임시 객체의 소멸 로그가 나옵니다.

STEP 04에서는 전체 소멸 로그를 하나의 고정 문자열과 비교하지 않습니다. 반환값·개수·아이템 순서와 값을 중심으로 확인하세요. 배열은 마지막에 Inventory 소멸자가 한 번 해제합니다.

## 6. 작은 확인 코드와 구현 순서

`void testInventoryOperations()`를 추가하고 `main()`에서 호출하세요. 이 함수에서는 변경 가능한 일반 지역 객체 `Inventory bag;`를 사용합니다. STEP 03의 const 가방 수명 실험은 그대로 유지합니다.

처음에는 다음과 같이 추가 하나와 조회부터 확인해 보세요.

```cpp
Inventory bag;
Item potion("Potion", 50);

bool added = bag.add(potion); // 상태 변경은 assert 밖에서 실행합니다.
assert(added);
assert(bag.getSize() == 1);

const Inventory& view = bag;
const Item* first = view.get(0);
assert(first != nullptr);
assert(first->getName() == "Potion");
assert(first->getPrice() == 50);
```

`add`와 `get`이 동작하면 다음 순서로 확장하세요.

1. 빈 이름과 용량 초과 거부를 확인합니다.
2. `remove`를 구현하고 중간 삭제 후 순서를 확인합니다.
3. 경계값, 재추가, 복사 독립성을 확인합니다.

테스트의 `add`, `remove`, `setPrice` 호출은 모두 assert 밖에서 실행하고 반환값을 따로 검사하세요. 검사 성공 안내 문구는 검사가 끝난 뒤 출력합니다.

## 7. 필수 확인 사례

아래 표의 순서대로 같은 가방으로 확인합니다. 실패 시에는 개수뿐 아니라 기존 이름·가격도 유지되는지 확인하세요.

| 동작 | 기대 결과 |
| --- | --- |
| 빈 가방 생성 | 개수 0, 용량 3 |
| 빈 가방 get(0), get(-1) | nullptr |
| 빈 가방 remove(0) | false, 개수 0 |
| 빈 이름 Item 추가 | false, 개수 0 |
| Potion/50, Sword/120, Stone/0 차례로 추가 | 각각 true, 최종 개수 3 |
| const 참조로 인덱스 0·1·2 조회 | 위 이름·가격을 순서대로 반환 |
| 네 번째 Shield/90 추가 | false, 개수 3, 기존 내용 유지 |
| get(-1), get(3), get(100) | 모두 nullptr |
| remove(-1), remove(3), remove(100) | 모두 false, 기존 내용 유지 |
| remove(1) | true, Potion/50 → Stone/0 순서, 개수 2 |
| get(2) | nullptr: 용량 안이지만 사용 구간 밖 |
| Shield/90 추가 | true, Potion → Stone → Shield, 개수 3 |
| remove(2): 마지막 항목 삭제 | true, Potion → Stone, 개수 2 |
| remove(0): 첫 항목 삭제 | true, Stone/0만 남음, 개수 1 |
| remove(0): 마지막 남은 항목 삭제 | true, 개수 0 |
| 다시 remove(0), get(0) | 각각 false, nullptr |
| Potion/50 다시 추가 | true, 개수 1, 이름·가격 정상 |

모든 과정에서 `getCapacity()`는 3이어야 합니다. 별도의 블록에서 새 가방을 만들고 다음도 확인하세요.

- 같은 이름의 Potion을 두 번 추가하면 둘 다 성공합니다.
- 이름이 있는 가격 0의 Item은 추가할 수 있습니다.
- 외부 Item을 추가한 뒤 외부 객체의 이름·가격을 바꿔도 가방에 저장한 값은 그대로입니다. 예를 들어 Potion/50을 추가한 뒤 원본을 Changed/80으로 바꾸고, 가방에는 여전히 Potion/50이 있는지 검사합니다.
- 원본 Item이 내부 블록 종료로 소멸해도 가방에 복사한 내용은 남습니다.

## 8. 컴파일과 실행

`ooplearn/2026/09/18`에서 실행하세요. `inventory_lab/Makefile`은 다른 파일인 `main.cpp`를 빌드합니다.

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wshadow test.cpp -o /tmp/cppl_step04
/tmp/cppl_step04

g++ -std=c++17 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer test.cpp -o /tmp/cppl_step04_sanitized
/tmp/cppl_step04_sanitized
```

일반 빌드는 경고 없이 성공하고 모든 검사를 통과해야 합니다. sanitizer 실행에서는 배열 범위 초과나 잘못된 해제가 없는지 확인합니다. LeakSanitizer가 ptrace 제한을 명시하며 실패하는 경우에는 STEP 03의 안내대로 누수 검사를 제외한 결과와 누수 검사 미완료를 구분해 기록하세요.

## 9. 제출 및 완료 기준

코드와 실행 결과를 보여주시고 다음을 설명해 주세요.

1. 조회 가능한 범위를 capacity_가 아니라 size_로 검사하는 이유는 무엇인가요?
2. add의 매개변수는 참조인데, 외부 Item을 바꿔도 가방의 값이 유지되는 이유는 무엇인가요?
3. get이 반환한 포인터를 호출자가 delete하면 안 되는 이유는 무엇인가요?
4. 중간 항목 삭제 시 왜 뒤의 항목을 앞으로 옮기며, 왜 마지막 슬롯을 기본값으로 되돌리나요?

STEP 03의 소유권 보호와 이번 단계의 확인 사례를 충족하면 STEP 04 구현을 완료합니다. 다음 단계에서는 1부터 시작하는 화면 번호, 메뉴, 잘못된 입력과 EOF 처리를 연결합니다.
