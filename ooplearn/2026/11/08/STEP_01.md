# STEP 01 — `rand()`에서 `<random>`으로: 엔진·분포·시드

## 학습 목표

- `<random>`이 난수 생성을 **엔진 / 분포 / 시드** 세 부품으로 나눈 이유를 설명할 수 있습니다.
- `std::uniform_int_distribution`으로 정수 범위를 균등하게 뽑을 수 있습니다.
- `rand() % n`이 왜 치우칠 수 있는지 숫자로 계산할 수 있습니다.

## 1. 세 부품

| 부품 | 하는 일 | 예 |
| --- | --- | --- |
| 엔진 | 내부 상태를 갖고, 호출할 때마다 정해진 범위의 **비트 덩어리**(부호 없는 정수)를 냅니다 | `std::mt19937`, `std::minstd_rand` |
| 분포 | 엔진의 출력을 **원하는 모양**(1~45 균등, 정규분포 등)으로 바꿉니다 | `std::uniform_int_distribution<int>(1, 45)` |
| 시드 | 엔진의 **시작 상태**를 정합니다 | 고정값 `42`, `std::random_device`, `std::seed_seq` |

`rand()`는 이 셋이 한 함수에 섞여 있습니다. 엔진은 숨겨진 전역 하나, 분포는 없으니 `%`로 직접 만들어야 하고, 시드는 `srand()`로 전역 상태를 바꿉니다.

## 2. `rand() % n`의 편향

`rand()`는 `0 ~ RAND_MAX`를 냅니다. C 표준은 `RAND_MAX >= 32767`만 보장합니다(Windows MSVC는 정확히 32767, 리눅스 glibc는 2147483647).

RAND_MAX가 32767이면 가능한 값이 32768개입니다. `32768 = 45 × 728 + 8`이므로, `% 45` 결과 0~7(번호 1~8)은 729번, 나머지는 728번 나옵니다. 번호 1~8이 약 0.14% 더 자주 나옵니다. glibc처럼 RAND_MAX가 크면 편향은 아주 작아지지만, **구현에 따라 달라진다**는 것이 핵심 문제입니다.

`uniform_int_distribution`은 이런 편향 없이 균등하게 만들도록 요구됩니다(내부적으로 남는 구간을 버리고 다시 뽑는 방식 등).

## 3. 작은 완성 예제 — 주사위 60만 번

`practice/dice.cpp`로 저장하고 실행해 보세요.

```cpp
#include <array>
#include <iostream>
#include <random>

int main() {
    std::mt19937 engine(2026);                                // 엔진 + 고정 시드
    std::uniform_int_distribution<int> die(1, 6);             // 분포: 1~6 균등

    std::array<int, 7> counts{};                              // counts[1]..counts[6] 사용
    const int rolls = 600000;
    for (int i = 0; i < rolls; ++i) {
        ++counts[die(engine)];                                // 분포에 엔진을 넘겨 호출
    }
    for (int face = 1; face <= 6; ++face) {
        std::cout << face << ": " << counts[face] << " (기대 " << rolls / 6 << ")\n";
    }
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic practice/dice.cpp -o .build/dice && ./.build/dice
```

살펴볼 점:

- 분포는 `die(engine)`처럼 **엔진을 인자로 받아** 동작합니다. 분포는 상태가 거의 없고, 상태는 엔진에 있습니다.
- 시드 `2026`을 바꾸지 않으면 몇 번을 실행해도 같은 결과가 나옵니다. 이유는 STEP 04에서 다룹니다.

## 4. 완성 코드에서 읽을 곳

- [random_source.cpp](random_source.cpp)의 `EngineSource::uniform` — 위 예제와 같은 두 줄입니다.
- 같은 파일의 `LegacyRandSource::uniform` — `lo + std::rand() % (hi - lo + 1)`. 의도적으로 남겨 둔 나쁜 예시입니다.
- 두 함수가 같은 인터페이스(`NumberSource::uniform`)를 구현하므로 로또 코드는 차이를 모릅니다. 이 구조는 STEP 06에서 다룹니다.

## 5. 실습 과제

1. `dice.cpp`에 두 번째 실험을 추가합니다. 같은 60만 번을 `std::rand() % 6 + 1`로 굴려 빈도를 나란히 출력하세요. 이 환경(glibc)에서 차이가 보이나요?
2. 2절의 계산을 `RAND_MAX`가 32767일 때 `% 6`에 대해 해 보세요. 어떤 눈이 몇 번씩 나오나요? (힌트: 32768을 6으로 나눈 몫과 나머지)
3. 완성 프로그램으로 두 방식을 비교해 봅니다.

   ```bash
   ./.build/lotto --engine legacy-rand pick 3
   ./.build/lotto --engine mt19937 pick 3
   ```

   눈으로 보아서는 차이를 알 수 없습니다. 그렇다면 "좋은 난수"는 무엇으로 판단해야 할까요? 한두 문장으로 적어 두세요(STEP 03에서 다시 봅니다).

## 6. 확인 질문

1. `uniform_int_distribution<int> die(1, 6);`에서 `6`은 포함인가요, 제외인가요? (`std::uniform_real_distribution`과 비교해 보세요.)
2. 분포 객체를 반복문 안에서 매번 새로 만들어도 결과가 균등한가요? 완성 코드의 `EngineSource::uniform`이 그렇게 하는 이유를 추측해 보세요.
3. `rand()`의 전역 상태가 여러 모듈·스레드가 있는 프로그램에서 문제가 되는 이유는 무엇인가요? 실제 사례: [tests.cpp](tests.cpp)의 `ticketsFrom` 주석을 읽고, `legacy-rand` 공급원 두 개를 시드 42로 만든 뒤 번갈아 뽑으면 왜 서로 다른 번호가 나오는지 설명해 보세요.

## 완료 기준

- `dice.cpp`가 경고 없이 빌드되고 두 방식의 빈도를 출력합니다.
- 5절 2번 계산 결과와 3번의 생각을 적었습니다.
