# STEP 01 — 메뉴를 문자열 스트림으로 회귀 테스트하기

## 학습 목표와 시작 전 확인

- 사람이 직접 입력하지 않아도 `runMenu`의 동작을 반복 실행할 수 있게 합니다.
- STEP 03·04에서 `Item`과 `Inventory`를 고칠 때 **메뉴 동작이 그대로인지** 즉시 알려 주는 안전망을 만듭니다. 이런 테스트를 회귀 테스트(regression test)라고 합니다.
- `main`을 "테스트 실행"과 "대화형 실행"으로 나눕니다.

시작 조건: README의 시작 준비를 마쳐 `main.cpp`가 경고 없이 빌드되어야 합니다. 이번 단계에서는 `Item`·`Inventory`·`runMenu`의 코드를 **고치지 않습니다**. 테스트가 실패하면 먼저 테스트의 기대값이 STEP_05의 요구와 맞는지 확인하세요.

## 1. 이미 준비된 것: 스트림을 매개변수로 받는 함수

09/18 STEP 05에서 `runMenu(istream& input, ostream& output)`로 만든 덕분에, `cin`/`cout` 대신 문자열 스트림을 넘길 수 있습니다.

- `std::istringstream`: 미리 준비한 문자열을 입력처럼 읽힙니다. 문자열이 끝나면 EOF입니다.
- `std::ostringstream`: 출력된 내용을 문자열로 모읍니다. `.str()`로 꺼냅니다.

## 2. 작은 완성 예제

메뉴와 무관한 작은 함수로 테스트 방식을 먼저 확인합니다. 09/24 폴더에 `stream_demo.cpp`로 저장하고, `make`로 `.build/` 폴더가 만들어진 뒤 아래 명령으로 빌드해 보세요.

```cpp
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

// 한 줄에 정수 하나씩 읽어 합계를 출력합니다. 정수가 아닌 줄은 건너뜁니다.
void sumLines(std::istream& input, std::ostream& output) {
    std::string line;
    int total = 0;
    while (std::getline(input, line)) {
        std::istringstream parser(line);
        int value;
        if (parser >> value) {
            total += value;
        } else {
            output << "무시: " << line << '\n';
        }
    }
    output << "합계: " << total << '\n';
}

// 입력 문자열 하나로 함수를 실행하고, 출력 전체를 돌려줍니다.
std::string runSum(const std::string& text) {
    std::istringstream input(text);
    std::ostringstream output;
    sumLines(input, output);
    return output.str();
}

int main() {
    std::string out = runSum("10\nabc\n5");   // 마지막 줄에 줄바꿈이 없어도 읽힙니다.
    assert(out.find("무시: abc") != std::string::npos);
    assert(out.find("합계: 15") != std::string::npos);

    std::string empty = runSum("");            // 입력이 없으면 곧바로 EOF
    assert(empty == "합계: 0\n");

    std::cout << "stream demo 통과\n";
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic stream_demo.cpp -o .build/stream_demo
./.build/stream_demo
```

살펴볼 점:

- `runSum` 같은 **도우미 함수**가 입력 준비와 출력 수집을 한곳에 모읍니다. 시나리오마다 새 스트림을 만들기 때문에 각 테스트는 서로 영향을 주지 않습니다.
- `find`는 찾은 위치를, 찾지 못하면 `std::string::npos`를 반환합니다.
- 출력 전체를 `==`로 비교하는 방식은 정확하지만, 안내 문구를 조금만 바꿔도 깨집니다. 메뉴 테스트에서는 **핵심 문구의 포함 여부**를 주로 확인하세요.

## 3. 메뉴 테스트에 필요한 도구 두 가지

직접 작성할 도우미입니다.

1. `std::string runMenuWith(const std::string& text)` — 위 `runSum`과 같은 역할입니다.
2. `int countOf(const std::string& text, const std::string& needle)` — `needle`이 몇 번 나오는지 셉니다. "종료합니다."가 **정확히 한 번** 나오는지, 오류 문구가 **나오지 않았는지** 확인할 때 씁니다.

`countOf` 힌트: `find(needle, pos)`는 `pos` 위치부터 찾습니다. 찾을 때마다 `pos`를 `찾은 위치 + needle.size()`로 옮기면서 `npos`가 나올 때까지 반복합니다. `needle`이 빈 문자열이면 무한 반복이 되므로 먼저 거부하세요.

**순서 확인**: "삭제 후 목록"처럼 순서가 중요한 경우에는 기준 문구의 위치를 먼저 찾고, 그 위치부터 다음 문구를 찾습니다.

```cpp
size_t after = out.find("아이템이 삭제되었습니다.");
assert(after != std::string::npos);
assert(out.find("2. C / 30", after) != std::string::npos);
```

## 4. 구현할 함수와 main의 모양

- `void testMenu()` — 5절의 시나리오를 모두 실행합니다. 시나리오가 많으면 `testMenuAdd()`, `testMenuRemove()`처럼 나눠도 좋습니다.
- `main`은 테스트를 모두 실행한 뒤 통과 문구를 출력합니다. 대화형 메뉴는 `--menu` 인자를 줄 때만 실행합니다.

```cpp
#include <string>

int main(int argc, char* argv[]) {
    // argv[0]은 프로그램 이름, argv[1]부터 사용자가 준 인자입니다.
    if (argc > 1 && std::string(argv[1]) == "--menu") {
        // 대화형 실행
        return 0;
    }
    // 테스트 실행
    return 0;
}
```

```bash
./.build/main          # 테스트만 실행
./.build/main --menu   # 직접 메뉴 조작
```

주의: 테스트의 기대 동작(`runMenu`, `add`, `remove` 호출)을 `assert(...)` 괄호 **안에** 넣지 마세요. `NDEBUG`가 정의되면 괄호 안의 식이 통째로 사라집니다. 09/18 STEP 02에서 실제로 겪었던 문제입니다. 먼저 실행해 결과를 변수에 담고, 그 변수를 검사합니다.

## 5. 필수 확인 사례

각 시나리오는 `runMenuWith`를 새로 호출하므로 빈 가방에서 시작합니다. 예시 입력이 비어 있는 칸은 직접 작성하세요.

| # | 시나리오 | 예시 입력 | 확인할 내용 |
| --- | --- | --- | --- |
| 1 | 메뉴에서 곧바로 EOF | `""` | "종료합니다." 정확히 1회 |
| 2 | 줄바꿈 없는 마지막 0 | `"2\n0"` | 빈 가방 안내, "종료합니다." 정확히 1회 |
| 3 | 정상 3개 추가 후 목록 | | `1. A / 10`, `2. B / 20`, `3. C / 30`, `개수: 3 / 용량: 3` |
| 4 | 가득 찬 가방에서 추가 선택 후 바로 목록 | | "가득 찼습니다" 출력, 다음 줄 `2`가 이름으로 읽히지 않음(메뉴 오류 문구 0회, 목록 출력) |
| 5 | 화면 번호 2 삭제 | | 삭제 안내 **뒤에** `1. A / 10`, `2. C / 30` 순서 |
| 6 | 빈 이름 다음 줄에 목록 명령 | `"1\n\n2\n0\n"` | "이름이 비어 있습니다." 뒤에 빈 가방 안내 |
| 7 | 잘못된 가격 `-1`, `abc`, `50abc`, `1 2` | | 네 경우 모두 추가되지 않음(성공 문구 0회) |
| 8 | 잘못된 삭제 번호 `0`, `4`, `abc` | | 거부 안내, 이후 목록에 기존 항목 그대로 |
| 9 | 메뉴 `abc`, 빈 줄, `9` 뒤 정상 명령 | | 메뉴 오류 문구 3회, 이후 명령 정상 처리 |
| 10 | 가격을 읽기 전 EOF | `"1\nPotion\n"` | 성공 문구 0회, "종료합니다." 정확히 1회 |

## 6. 관찰 과제

테스트를 실행하면 `output` 문자열과 무관하게 터미널에 `[가방 생성]`, `[소멸] ...` 같은 줄이 섞여 나옵니다.

1. 이 줄들은 어디서 출력되며, 왜 `runMenuWith`가 돌려준 문자열에는 들어 있지 않나요?
2. 시나리오 3에서 아이템을 3개만 추가했는데 `[소멸]` 줄은 몇 번 나오나요? 세어서 적어 두세요. 이유는 STEP 02에서 확인합니다.

## 7. 컴파일과 실행

```bash
make -B CXXFLAGS="-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -g"
./.build/main
ASAN_OPTIONS=detect_leaks=0 make sanitize
```

## 막힐 때 확인할 힌트

- 시나리오가 끝나지 않고 멈추면: 입력 문자열 끝에 메뉴 `0`이 없더라도 EOF로 끝나야 합니다. 멈춘다면 `runMenu`가 아니라 테스트에서 `cin`을 넘기고 있지 않은지 확인하세요.
- 기대 문구를 찾지 못하면: 실패한 시나리오의 `out`을 `std::cout`으로 한 번 출력해 실제 문구와 비교합니다. 한글 문구는 복사해서 붙여 넣는 편이 안전합니다.
- 시나리오 4에서 `2`가 이름으로 읽히면: 그것은 테스트가 찾아낸 실제 버그입니다. 이 경우에만 `runMenu`를 고치고, 무엇을 고쳤는지 기록하세요.

## 8. 제출 및 완료 기준

- 10개 시나리오가 모두 `./.build/main`에서 통과하고, 경고 없이 빌드됩니다.
- `./.build/main --menu`로 직접 조작한 결과가 09/18과 같습니다.
- 6절 관찰 과제의 답과 `[소멸]` 횟수를 적었습니다.

이해 확인 질문:

1. 테스트마다 새 `istringstream`을 만드는 이유는 무엇인가요?
2. 출력 전체를 `==`로 비교하지 않고 핵심 문구만 확인한 선택의 장점과 한계는 무엇인가요?
3. 이 테스트가 통과한다는 사실은 무엇을 보장하고, 무엇을 보장하지 않나요?
