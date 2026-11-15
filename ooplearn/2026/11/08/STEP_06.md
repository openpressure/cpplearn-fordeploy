# STEP 06 — 인터페이스, 템플릿 어댑터, 팩토리

## 학습 목표

- 실행 중에 엔진을 고르는 구조(가상 함수)와 엔진 종류마다 코드를 찍어 내는 구조(템플릿)를 함께 쓰는 이유를 설명합니다.
- `std::unique_ptr`를 반환하는 팩토리 함수와 가상 소멸자의 역할을 이해합니다.
- 완성 코드에 새 엔진을 직접 추가하고, 테스트로 확인합니다.

## 1. 문제: 엔진은 타입이 모두 다르다

`std::mt19937`과 `std::ranlux48`은 공통 부모 클래스가 없는 서로 다른 타입입니다. 그런데 엔진 이름은 실행 중에 `--engine`으로 정해집니다. 그래서 두 층을 둡니다.

```
로또 코드(pickByRejection 등) ──> NumberSource&  (가상 함수: 실행 중 선택)
                                       ▲
              ┌────────────────────────┼─────────────────────────┐
   EngineSource<std::mt19937>   EngineSource<std::ranlux48> ...   LegacyRandSource   DeviceSource
   (템플릿: 컴파일 중 엔진 종류마다 클래스 생성)
```

- [random_source.h](random_source.h)의 `NumberSource`는 순수 가상 함수만 가진 인터페이스입니다. 로또 코드는 이것만 압니다.
- [random_source.cpp](random_source.cpp)의 `EngineSource<Engine>`은 템플릿 클래스이면서 `NumberSource`를 상속합니다. `EngineSource<std::mt19937>`, `EngineSource<std::ranlux48>`은 컴파일러가 만들어 주는 **서로 다른 클래스**이지만 같은 인터페이스를 구현합니다.
- 구현 클래스들은 `.cpp`의 익명 이름공간에 숨겨져 있습니다. 헤더를 포함하는 쪽은 `NumberSource`와 `makeSource`만 봅니다.

## 2. 팩토리와 소유권

```cpp
std::unique_ptr<NumberSource> makeSource(const std::string& key, std::optional<std::uint64_t> seed);
```

- 반환 타입이 부모 포인터이므로 호출하는 쪽은 실제 타입을 모릅니다.
- `unique_ptr`가 소유권을 나타냅니다. 호출한 쪽이 유일한 주인이고, 범위를 벗어나면 자동으로 삭제됩니다.
- `NumberSource`의 소멸자가 `virtual`이어야 하는 이유: `unique_ptr<NumberSource>`가 `delete`할 때 실제 타입(`EngineSource<std::mt19937>`)의 소멸자까지 호출되게 하려면 소멸자가 가상이어야 합니다. 그렇지 않으면 미정의 동작입니다.
- `final`은 "이 클래스를 더 상속하지 않음"을 표시합니다. 의도를 드러내고, 컴파일러가 가상 호출을 최적화할 여지를 줍니다.

## 3. 템플릿 하나에 들어간 두 종류의 다형성

| | 템플릿 (`EngineSource<Engine>`, `nanosPerCall<Generator>`) | 가상 함수 (`NumberSource`) |
| --- | --- | --- |
| 결정 시점 | 컴파일 시간 | 실행 시간 |
| 요구 조건 | "이 연산이 문법적으로 되면 됨" (`engine()`, `engine.seed(seq)`) | 부모 클래스를 상속하고 함수를 재정의 |
| 비용 | 타입마다 코드가 생김, 호출은 인라인 가능 | 호출마다 간접 호출 |
| 이 예제에서 | 엔진마다 어댑터 생성, 벤치마크 측정 | `--engine` 선택 |

`bench.cpp`가 `NumberSource`를 거치지 않고 템플릿으로 엔진을 직접 호출하는 이유가 여기 있습니다. 원시 엔진 속도를 잴 때는 가상 호출 비용을 빼야 합니다.

## 4. 작은 완성 예제 — 인터페이스와 템플릿 어댑터의 최소형

`practice/adapter_demo.cpp`로 저장합니다.

```cpp
#include <iostream>
#include <memory>
#include <random>
#include <string>

class Source {
public:
    virtual ~Source() = default;
    virtual int roll() = 0;
};

template <class Engine>
class EngineDie final : public Source {
public:
    explicit EngineDie(unsigned seed) : engine_(seed) {}
    int roll() override { return std::uniform_int_distribution<int>(1, 6)(engine_); }

private:
    Engine engine_;
};

std::unique_ptr<Source> make(const std::string& name) {
    if (name == "mt") return std::make_unique<EngineDie<std::mt19937>>(1);
    if (name == "lux") return std::make_unique<EngineDie<std::ranlux24>>(1);
    return nullptr;
}

int main(int argc, char* argv[]) {
    const std::string name = argc > 1 ? argv[1] : "mt";
    std::unique_ptr<Source> die = make(name);
    if (!die) {
        std::cerr << "unknown: " << name << '\n';
        return 1;
    }
    for (int i = 0; i < 5; ++i) std::cout << die->roll() << ' ';
    std::cout << '\n';
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic practice/adapter_demo.cpp -o .build/adapter_demo
./.build/adapter_demo mt
./.build/adapter_demo lux
```

실험: 복사본(`practice/adapter_novirt.cpp`)에서 `Source`의 `virtual ~Source() = default;`를 지우고 `-Wall -Wextra`로 빌드해 보세요. 이 환경(g++ 11)에서는 **경고가 나오지 않습니다.** `delete`가 `std::unique_ptr` 내부, 즉 표준 라이브러리 헤더 안에서 일어나고, 컴파일러는 시스템 헤더 안의 경고를 기본적으로 숨기기 때문입니다. "경고가 없으니 안전하다"가 성립하지 않는 사례입니다.

이어서 확인해 볼 것:

1. `EngineDie`에 `~EngineDie() { std::cout << "~EngineDie\n"; }`를 추가하고, 가상 소멸자가 있을 때와 없을 때 출력을 비교하세요. 없을 때는 미정의 동작이므로 어떤 결과도 보장되지 않지만, 보통 이 줄이 출력되지 않습니다.
2. `unique_ptr` 대신 직접 `Source* raw = new EngineDie<std::mt19937>(1); delete raw;`를 `main`에 써 보세요. 이번에는 `delete`가 사용자 코드에 있으므로 `-Wall`이 `-Wdelete-non-virtual-dtor` 경고를 낼 것으로 예상됩니다. 실제로 나오는지 확인해 기록하세요.

## 5. 실습 과제 — 완성 코드에 `ranlux48_base` 추가하기

이 과제만 완성 코드를 직접 고칩니다. 시작 전에 `make test`가 통과하는지 확인하고, 필요하면 `git diff`로 변경을 확인하세요.

1. 어디를 고쳐야 하는지 **먼저 목록으로 적으세요.** (힌트: 4곳 — 엔진 목록, 팩토리, 벤치마크, 그리고 테스트에서 자동으로 검사되는 부분이 어디인지 확인)
2. `ranlux48_base`를 `ranlux24_base` 바로 뒤에 추가합니다.
3. `make test`, `./.build/lotto engines`, `./.build/lotto --engine ranlux48_base --seed 1 pick 3`, `make bench`로 확인합니다.
4. 돌아보기: `testReproducibility`와 `testPickInvariants`가 새 엔진을 고치지 않고도 검사하는 이유는 무엇인가요? 반대로 목록에는 넣고 팩토리에 넣는 것을 잊으면 어느 테스트가 알려 주나요?
5. (선택) `makeSource`의 `if` 사슬과 `engineCatalog()`가 같은 이름을 두 번 적고 있습니다. 한쪽만 고치는 실수를 막으려면 어떻게 바꿀 수 있을까요? 설계만 적고, 구현은 다음 리뷰에서 함께 정합니다.

## 6. 명령줄 처리 읽기 (선택)

[main.cpp](main.cpp)에서 다음을 확인하세요.

- `parseNumber`는 `std::from_chars`로 **문자열 전체**가 정수일 때만 받아들입니다. `12abc`, 빈 문자열, 음수 시드가 각각 어떻게 거부되는지 실행해 보세요.
- 모든 오류는 `std::invalid_argument`로 던져지고, `main`의 `catch` 한 곳에서 "오류: ..."로 출력됩니다. `Ticket` 생성자의 메시지가 그대로 사용자에게 보이는 경로를 따라가 보세요.

## 7. 확인 질문

1. `EngineSource`를 템플릿 없이 만들려면 어떻게 해야 하나요? 그 방식의 단점은 무엇인가요?
2. `pickByRejection(NumberSource&)`가 `unique_ptr<NumberSource>`가 아니라 참조를 받는 이유는 무엇인가요? (소유권과 사용의 구분)
3. 새 엔진을 추가할 때 `lotto.cpp`(로또 규칙)를 고칠 필요가 없었습니다. 이것은 어떤 설계 원칙의 결과인가요?

## 완료 기준

- `adapter_demo.cpp`가 동작하고 가상 소멸자 실험 결과를 적었습니다.
- `ranlux48_base`가 추가된 상태에서 `make test`가 경고 없이 통과합니다.
- 5절 4번과 7절 질문에 답했습니다.
