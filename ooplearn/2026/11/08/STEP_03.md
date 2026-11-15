# STEP 03 — 엔진 계보와 속도·품질 측정

## 학습 목표

- 표준 라이브러리의 엔진 템플릿 세 가지와 어댑터 세 가지를 구분합니다.
- 약하고 빠른 엔진부터 강하고 느린 엔진까지 직접 측정하고, **빠름과 강함이 한 축이 아님**을 확인합니다.
- 벤치마크는 최적화 빌드에서 해야 하는 이유를 압니다.

## 1. 엔진 계보

표준 엔진은 "기본 엔진 템플릿"과 그것을 감싸는 "어댑터"로 나뉩니다. 이름 있는 엔진들은 이것들에 매개변수를 채운 별칭입니다.

| 종류 | 템플릿 | 별칭 | 아이디어 |
| --- | --- | --- | --- |
| 기본 | `linear_congruential_engine` | `minstd_rand0`, `minstd_rand` | `x = a·x + c mod m` (STEP 02) |
| 기본 | `subtract_with_carry_engine` | `ranlux24_base`, `ranlux48_base` | 몇 칸 전 값끼리 빼고 자리올림을 넘김. 빠르지만 단독으론 상관이 남음 |
| 기본 | `mersenne_twister_engine` | `mt19937`, `mt19937_64` | 큰 비트 상태를 꼬고 tempering (STEP 02) |
| 어댑터 | `discard_block_engine` | `ranlux24`, `ranlux48` | 기본 엔진 출력 p개 중 r개만 쓰고 나머지는 버림 |
| 어댑터 | `shuffle_order_engine` | `knuth_b` | 출력을 표에 담아 두고 순서를 섞어 꺼냄 |
| 어댑터 | `independent_bits_engine` | (별칭 없음) | 여러 출력을 이어 붙여 원하는 비트 수를 만듦 |

`std::random_device`는 이 계보 밖에 있습니다. 상태로 수를 계산하는 PRNG가 아니라 OS·하드웨어의 엔트로피를 읽습니다. 리눅스 libstdc++에서는 보통 CPU 하드웨어 난수나 커널 난수를 쓰지만, 표준은 비결정적임을 보장하지 않습니다(`entropy()` 함수가 있으나 구현마다 의미가 달라 신뢰하기 어렵습니다).

`ranlux`의 "lux"는 luxury(사치)입니다. 출력을 많이 버릴수록 남은 출력 사이의 상관이 사라진다는 것이 이론(Lüscher)으로 뒷받침되며, 그 대가로 느립니다.

## 2. 대략적인 품질 순서

[random_source.cpp](random_source.cpp)의 `engineCatalog()`가 이 순서를 담고 있습니다. `./.build/lotto engines`로 확인하세요.

```
legacy-rand < minstd_rand0 < minstd_rand < ranlux24_base ≈ knuth_b < mt19937 ≈ mt19937_64 < ranlux24 < ranlux48
(별도) random_device — 비결정적, PRNG 아님
```

이 순서는 통계 검정 결과의 경향을 요약한 것이지 엄밀한 순위가 아닙니다. 특히 **표준의 어느 엔진도 암호학적으로 안전하지 않습니다.** "가장 강한 PRNG"인 `ranlux48`도 통계적 성질이 좋다는 뜻일 뿐, 공격자가 출력을 보고 예측하지 못한다는 보장은 없습니다.

## 3. 측정 코드 읽기

[bench.cpp](bench.cpp)를 엽니다.

- `nanosPerCall`은 템플릿입니다. 엔진, `random_device`, `rand()`를 감싼 람다를 모두 같은 코드로 측정합니다. 공통점은 "인자 없이 `generate()`로 호출할 수 있다"는 것뿐입니다.
- `volatile std::uint64_t g_sink`: 결과를 어딘가에 남기지 않으면 `-O2` 최적화가 반복문 전체를 지울 수 있습니다.
- `#ifndef __OPTIMIZE__`: GCC·Clang은 `-O1` 이상에서 이 매크로를 정의합니다. 디버그 빌드로 측정하면 경고를 출력합니다.
- `ns/ticket`은 로또 한 장(중복 거절 포함 6개)을 뽑는 시간입니다. 가상 함수 호출과 `vector` 할당이 포함됩니다.

## 4. 실습 과제

1. **측정 전에** 아래 표의 "예측 순위" 칸을 채우세요(1 = 가장 빠름). `state(B)`도 예측해 보세요.

   | 엔진 | 예측 순위 | 실제 ns/call | 실제 state(B) |
   | --- | --- | --- | --- |
   | legacy-rand | | | |
   | minstd_rand0 | | | |
   | minstd_rand | | | |
   | ranlux24_base | | | |
   | knuth_b | | | |
   | mt19937 | | | |
   | mt19937_64 | | | |
   | ranlux24 | | | |
   | ranlux48 | | | |
   | random_device | | | |

2. 측정합니다. 세 번 실행해 값이 얼마나 흔들리는지도 보세요.

   ```bash
   make bench
   make bench ARGS=20000000      # 호출 수를 늘리면 덜 흔들립니다
   ```

3. 같은 측정을 디버그 빌드로 실행해 비교합니다. 어떤 엔진이 가장 크게 느려지나요?

   ```bash
   ./.build/lotto bench
   ```

4. 결과를 보고 답하세요.
   - `mt19937`은 `minstd_rand`보다 빠른가요, 느린가요? 품질은 어느 쪽이 좋은가요?
   - `ranlux24`와 `ranlux24_base`의 속도 차이는 1절의 "p개 중 r개만 사용"(223개 중 23개)으로 설명되나요?
   - `mt19937`의 `state(B)`가 2496(= 624 × 4)이 아니라면 이유는 무엇일까요? (힌트: `std::mt19937`의 결과 타입은 `std::uint_fast32_t`이고, 이 환경에서 그 크기는?)
   - `ns/call`과 `ns/ticket`의 비율이 엔진마다 다른 이유는 무엇일까요?

## 5. 확인 질문

1. 로또 번호 수천 장을 뽑는 프로그램에서 `ranlux48`을 쓰면 체감할 만큼 느린가요? 어떤 상황이면 차이가 의미 있어지나요?
2. 디버그 빌드의 벤치마크 결과를 근거로 엔진을 고르면 안 되는 이유는 무엇인가요?
3. "이 프로그램의 기본 엔진은 무엇이어야 하는가?"에 답하고 근거를 두 가지 적어 보세요.

## 완료 기준

- 예측표와 실제 측정값을 함께 기록했습니다(`-O2`와 디버그 각 1회 이상).
- 4절 4번 질문에 답했습니다.
