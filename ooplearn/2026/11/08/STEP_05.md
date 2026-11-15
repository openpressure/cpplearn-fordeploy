# STEP 05 — 중복 없는 6개와 당첨 판정: 불변식과 확률

## 학습 목표

- 생성자에서 불변식을 검사해 "존재하는 객체는 항상 올바르다"를 보장하는 클래스 설계를 이해합니다.
- 중복 없이 뽑는 두 방법(거절 샘플링, 부분 Fisher–Yates)을 비교합니다.
- 등수별 당첨 확률을 조합으로 계산하고, 시뮬레이션 결과와 비교합니다.

## 1. 불변식을 지키는 `Ticket`과 `Draw`

[lotto.h](lotto.h)를 엽니다.

- `Ticket`의 불변식: **1~45 범위, 서로 다른 6개, 오름차순.** 생성자가 개수 → 범위 → 중복 순으로 검사하고, 어기면 `std::invalid_argument`를 던집니다.
- 멤버를 바꾸는 함수가 없습니다. 만들어진 뒤에는 불변식이 깨질 방법이 없습니다.
- 정렬이 불변식에 포함되어 있으므로 `contains`가 `std::binary_search`를 쓸 수 있습니다.
- `Draw`는 `Ticket`을 멤버로 가지므로 당첨 번호 6개의 검사를 재사용하고, 자기 몫인 "보너스는 범위 안, 당첨 번호와 겹치지 않음"만 추가로 검사합니다. 초기화 목록에서 멤버를 만든 뒤 본문에서 검사합니다(09/24에서 다룬 초기화 목록).

이 설계 덕분에 `checkTicket`은 입력이 올바른지 다시 확인하지 않습니다. 검사는 경계(생성자)에서 한 번만 합니다.

## 2. 중복 없이 뽑는 두 방법

**거절 샘플링** (`pickByRejection`): 1~45를 하나 뽑고, 이미 뽑았으면 버리고 다시 뽑습니다. 6번째에서도 겹칠 확률이 5/45로 낮아서 평균 약 6.36회면 끝납니다. 구현이 짧고, 요청하신 `uniform_int_distribution(1, 45)`을 그대로 씁니다.

**부분 Fisher–Yates** (`pickByShuffle`, 내부 `partialShuffle`): 1~45를 배열에 담고, i = 0..5에 대해 `[i, 44]` 중 하나를 골라 i번째와 바꿉니다. 정확히 6번 호출로 끝나며, 뽑을 개수가 범위에 가까울수록(예: 45개 중 40개) 거절 방식보다 훨씬 유리합니다. `drawWinning`은 같은 방법으로 7개를 뽑아 마지막을 보너스로 씁니다.

두 방법 모두 모든 6개 조합이 같은 확률로 나옵니다. 다만 같은 엔진·시드에서도 엔진을 소비하는 방식이 달라 결과가 다릅니다(STEP 04 과제 3번).

## 3. 등수 판정과 확률

[lotto.cpp](lotto.cpp)의 `checkTicket`과 `waysToGet`을 보세요. 당첨 번호가 아닌 수는 45 − 6 = 39개이며, 그중 하나가 보너스입니다.

| 등수 | 조건 | 경우의 수 | 확률 |
| --- | --- | --- | --- |
| 1등 | 6개 일치 | 1 | 1 / 8,145,060 |
| 2등 | 5개 + 보너스 | C(6,5) × 1 = 6 | 약 1 / 1,357,510 |
| 3등 | 5개 (보너스 아님) | C(6,5) × 38 = 228 | 약 1 / 35,724 |
| 4등 | 4개 | C(6,4) × C(39,2) = 11,115 | 약 1 / 733 |
| 5등 | 3개 | C(6,3) × C(39,3) = 182,780 | 약 1 / 45 |

전체 경우의 수는 C(45,6) = 8,145,060입니다. 4·5등에서는 보너스가 맞아도 등수가 오르지 않습니다(테스트 `testRanks`에서 확인).

`combinations`는 `n!`을 직접 계산하지 않습니다. 45!은 `long long`에 담기지 않기 때문입니다. 대신 곱하고 나누기를 번갈아 하며, 매 단계 값이 C(n−k+i, i)라서 항상 나누어떨어집니다.

## 4. 작은 완성 예제 — `std::shuffle`과 `std::sample`

표준 알고리즘은 엔진(UniformRandomBitGenerator)을 직접 받습니다. `practice/std_pick.cpp`로 저장합니다.

```cpp
#include <algorithm>
#include <iostream>
#include <iterator>
#include <numeric>
#include <random>
#include <vector>

int main() {
    std::mt19937 engine(7);

    std::vector<int> pool(45);
    std::iota(pool.begin(), pool.end(), 1);           // 1, 2, ..., 45

    std::vector<int> sampled;
    std::sample(pool.begin(), pool.end(), std::back_inserter(sampled), 6, engine);
    // std::sample은 원래 순서를 유지하며 6개를 고릅니다(이 경우 이미 오름차순).

    for (int n : sampled) {
        std::cout << n << ' ';
    }
    std::cout << '\n';
}
```

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic practice/std_pick.cpp -o .build/std_pick && ./.build/std_pick
```

## 5. 실습 과제

1. `std_pick.cpp`에 `std::shuffle`로 `pool` 전체를 섞은 뒤 앞 6개를 정렬해 출력하는 판본을 추가하세요. `std::sample`과 비교해 엔진 호출 횟수는 어느 쪽이 많을까요?
2. 3절 표의 4등·5등 경우의 수를 손으로 계산해 보세요(C(39,2), C(39,3)).
3. 시뮬레이션을 실행해 관측값이 이론값에 가까운지 봅니다.

   ```bash
   ./.build/lotto --seed 1 simulate 1000000
   ./.build/lotto --seed 1 --method shuffle simulate 1000000
   ./.build/lotto --engine minstd_rand0 --seed 1 simulate 1000000
   ```

   100만 장이면 1등 기대값은 약 0.12장입니다. 1등이 0이 나오는 것은 정상인가요? 5등 관측값이 기대값에서 얼마나 벗어나면 "이상하다"고 볼 수 있을까요? (힌트: 기대값이 약 22,440일 때 표준편차는 대략 √22,440 ≈ 150)
4. 아래 사례가 맞는지 손으로 판정한 뒤 `check` 명령으로 확인하세요.

   ```bash
   ./.build/lotto check 1 2 3 4 5 7  --win 1 2 3 4 5 6 --bonus 7    # ?
   ./.build/lotto check 1 2 3 4 7 8  --win 1 2 3 4 5 6 --bonus 7    # ?
   ./.build/lotto check 1 2 3 4 5 5  --win 1 2 3 4 5 6 --bonus 7    # ?
   ./.build/lotto check 1 2 3 4 5 6  --win 1 2 3 4 5 6 --bonus 6    # ?
   ```

## 6. 확인 질문

1. `Ticket`에 `setNumbers` 같은 함수를 추가하면 무엇이 깨지나요? 꼭 필요하다면 어떻게 설계해야 하나요?
2. 생성자가 실패를 알리는 방법으로 예외 대신 `bool isValid()`를 두면 어떤 코드가 늘어나나요?
3. 거절 샘플링이 "끝나지 않을" 가능성은 있나요? 45개 중 44개를 뽑는다면 어떤 방법을 쓰겠습니까?
4. `for (int n : pickByRejection(src).numbers())`는 왜 위험한가요? `numbers()`가 무엇을 반환하는지, 임시 `Ticket`이 언제 소멸하는지로 설명하세요. ([tests.cpp](tests.cpp)의 `testPickInvariants` 주석 참고. `ASAN_OPTIONS=detect_leaks=0 make sanitize`가 이 실수를 `stack-use-after-scope`로 잡아냅니다.)

## 완료 기준

- `std::shuffle` 판본이 동작하고 엔진 호출 횟수 질문에 답했습니다.
- 시뮬레이션 3회의 결과를 기록하고, 관측값과 이론값의 차이를 해석했습니다.
- 4번 사례의 손 판정과 실제 결과가 일치합니다.
