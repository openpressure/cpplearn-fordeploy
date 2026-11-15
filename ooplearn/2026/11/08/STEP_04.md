# STEP 04 — 시드와 재현성

## 학습 목표

- 고정 시드, `std::random_device`, `std::seed_seq`의 역할을 구분합니다.
- `mt19937`에 32비트 시드 하나만 주는 것이 왜 부족한지 설명할 수 있습니다.
- **엔진 출력은 플랫폼 간에 재현되지만, 분포 결과는 그렇지 않다**는 사실을 압니다.

## 1. 시드 세 가지

| 방법 | 코드 | 결과 |
| --- | --- | --- |
| 고정 시드 | `std::mt19937 engine(42);` | 실행마다 같은 수열. 테스트·디버깅·재현에 필요 |
| 무작위 시드 | `std::mt19937 engine(std::random_device{}());` | 실행마다 다름. 다만 시작 상태가 2^32가지뿐 |
| 여러 단어 시드 | `std::seed_seq seq{d(), d(), ...}; std::mt19937 engine(seq);` | 시드 재료를 섞어 엔진 상태 전체에 펼침 |

`mt19937`의 상태는 19937비트인데, 32비트 시드 하나로 시작하면 가능한 시작점은 약 43억 개입니다. 로또 한 번 뽑기에는 충분해 보여도, "같은 시작점에서 출발한 두 사용자"가 생길 수 있는 크기입니다(생일 문제: 약 7.7만 명이면 충돌 확률이 50%를 넘습니다).

`std::seed_seq`는 입력 단어들을 섞어서 엔진이 요구하는 만큼의 상태 단어를 만들어 줍니다. 단, `seed_seq` 자체도 완벽하지 않아 "모든 상태에 도달 가능"을 보장하지는 않습니다. 학습 수준에서는 "단어 하나보다 여러 개가 낫다"까지 기억하면 됩니다.

## 2. 완성 코드에서 읽을 곳

[random_source.cpp](random_source.cpp)의 `makeSeedWords`와 `EngineSource` 생성자를 보세요.

- `--seed N`이 있으면: 64비트 `N`을 32비트 두 단어로 나눠 `seed_seq`에 넣습니다.
- 없으면: `random_device`에서 8단어를 읽어 `seed_seq`에 넣습니다.
- `random_device`에 `--seed`를 주면 거부합니다. 재현할 수 없는 엔진에 시드를 주면 사용자가 재현을 기대하게 되기 때문입니다.
- `legacy-rand`는 `srand(unsigned)`만 있으므로 64비트 시드의 하위 비트만 씁니다.

## 3. 작은 완성 예제 — 엔진은 같고 분포는 다를 수 있다

`practice/seed_demo.cpp`로 저장합니다.

```cpp
#include <iostream>
#include <random>

int main() {
    std::mt19937 a(42);
    std::mt19937 b(42);
    std::cout << "엔진 원시 출력: " << a() << " " << b() << '\n';   // 항상 같음, 어느 컴파일러든

    std::mt19937 c(42);
    std::uniform_int_distribution<int> lotto(1, 45);
    std::cout << "분포 결과: ";
    for (int i = 0; i < 6; ++i) {
        std::cout << lotto(c) << ' ';
    }
    std::cout << '\n';
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic practice/seed_demo.cpp -o .build/seed_demo && ./.build/seed_demo
```

`mt19937(42)`의 첫 출력은 표준 정의에 따라 정해지므로 어느 표준 라이브러리에서든 같습니다. 반면 `uniform_int_distribution`이 엔진 출력을 1~45로 바꾸는 **알고리즘은 표준이 정하지 않았습니다.** 그래서 같은 시드라도 GCC(libstdc++), Clang(libc++), MSVC에서 로또 번호가 다르게 나올 수 있습니다.

결론: `--seed 42`의 재현성은 "같은 엔진 + 같은 시드 + 같은 표준 라이브러리"에서만 성립합니다. 플랫폼 간 재현이 꼭 필요하면 분포를 직접 구현해야 합니다.

## 4. 실습 과제

1. 같은 명령을 두 번 실행해 결과가 같은지 확인하고, 시드만 바꿔 결과가 달라지는지 확인합니다.

   ```bash
   ./.build/lotto --seed 42 pick 3
   ./.build/lotto --seed 42 pick 3
   ./.build/lotto --seed 43 pick 3
   ./.build/lotto pick 3              # 시드 없음: 실행마다 다름
   ```

2. 같은 시드에서 엔진만 바꾸면 어떻게 되나요? `--engine minstd_rand --seed 42`와 `--engine mt19937 --seed 42`를 비교하세요.
3. 같은 시드에서 `--method reject`와 `--method shuffle`의 결과가 다른 이유를 설명하세요. 엔진이 같은데 왜 다를까요?
4. `seed_demo.cpp`를 `clang++`로도 빌드해 보세요. 이 환경의 `clang++`는 기본적으로 GCC의 libstdc++를 쓰므로 결과가 같을 가능성이 큽니다. 그렇다면 3절의 "다를 수 있다"는 무엇이 달라야 관찰되는 걸까요?

   ```bash
   clang++ -std=c++17 practice/seed_demo.cpp -o .build/seed_demo_clang && ./.build/seed_demo_clang
   ```

5. (선택) `seed_demo.cpp`에 `std::random_device rd; std::cout << rd.entropy();`를 추가해 이 환경의 값을 확인하세요. 이 값만으로 비결정성을 판단하면 안 되는 이유는 1절·STEP 03에 있습니다.

## 5. 확인 질문

1. 회귀 테스트([tests.cpp](tests.cpp)의 `testReproducibility`)는 시드를 고정합니다. 시드 없이 테스트하면 어떤 문제가 생기나요? 반대로 `testPickInvariants`는 시드를 주지 않습니다. 이 테스트에서는 왜 괜찮을까요?
2. 실제 추첨 방송처럼 "누구도 결과를 미리 알 수 없어야" 하는 상황이라면, 이번 프로그램의 어떤 선택지도 충분하지 않습니다. 이유는 무엇인가요?
3. `std::random_device`를 매번 직접 엔진처럼 쓰지 않고 시드 생성에만 쓰는 이유는 무엇인가요? (STEP 03의 측정값을 근거로)

## 완료 기준

- 4절 1~4번의 결과와 설명을 적었습니다.
- "무엇이 같으면 같은 번호가 나오는가?"에 세 가지 조건으로 답할 수 있습니다.
