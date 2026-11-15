# 2026-11-08 — `<random>`으로 만드는 CLI 로또: 엔진·분포·시드와 클래스 설계

한국식 6/45 로또(번호 6개 + 보너스 1개, 1~5등)를 뽑고 당첨을 확인하는 CLI 프로그램입니다. 이번 실습은 **완성된 예제를 먼저 제공**하고, 단계별로 그 코드를 읽고·실험하고·고쳐 보면서 `<random>`과 객체지향 설계를 익히는 방식입니다.

다루는 것:

- `<random>`의 세 부품: 엔진(engine), 분포(`std::uniform_int_distribution`), 시드(`std::seed_seq`, `std::random_device`)
- 메르센 소수와 메르센 트위스터(`std::mt19937`)의 관계
- 표준 엔진 전체를 약하고 빠른 것부터 강하고 느린 것까지 비교: `rand()` → `minstd_rand0` → … → `mt19937` → `ranlux48`, 그리고 PRNG가 아닌 `random_device`
- 불변식을 지키는 클래스(`Ticket`, `Draw`), 인터페이스 + 템플릿 어댑터 + 팩토리(`NumberSource`)

## 파일 구성

| 파일 | 역할 | 주로 보는 STEP |
| --- | --- | --- |
| `random_source.h/.cpp` | `NumberSource` 인터페이스, 엔진 어댑터, 엔진 목록, 팩토리 `makeSource` | 01, 02, 04, 06 |
| `lotto.h/.cpp` | `Ticket`, `Draw`, 등수 판정, 조합·확률, 번호 뽑기 2가지 | 05 |
| `bench.h/.cpp` | 엔진 속도 측정 | 03 |
| `main.cpp` | 명령줄 해석과 명령 실행 | 06 |
| `tests.cpp` | 회귀 테스트 (표준이 고정한 엔진 출력값 포함) | 02, 05 |
| `practice/` | **직접 만드는 실습 파일 위치** (처음엔 없음, 직접 만드세요) | 전체 |

## 빌드와 실행

`ooplearn/2026/11/08`에서 실행합니다.

```bash
make                 # .build/lotto, .build/tests 빌드 (-Wall -Wextra -Wpedantic -Wshadow)
make test            # 회귀 테스트
make run ARGS="pick 3"
make bench           # -O2 빌드로 엔진 속도 비교
ASAN_OPTIONS=detect_leaks=0 make sanitize   # ASan+UBSan으로 테스트 실행
```

`.build/lotto`를 직접 실행해도 됩니다.

```bash
./.build/lotto engines
./.build/lotto pick 5
./.build/lotto --seed 42 pick 3                       # 같은 시드 → 같은 번호
./.build/lotto --engine ranlux48 draw
./.build/lotto check 3 11 19 27 38 44                 # 무작위 추첨과 비교
./.build/lotto check 3 11 19 27 38 44 --win 3 11 19 27 38 45 --bonus 44   # 실제 당첨 번호와 비교
./.build/lotto simulate 1000000                       # 100만 장 구매 시뮬레이션
```

`ASAN_OPTIONS=detect_leaks=0`으로 실행한 결과는 메모리 오류·미정의 동작 검사이며, 누수 검사가 아닙니다.

실습 파일은 다음처럼 빌드합니다.

```bash
mkdir -p practice
g++ -std=c++17 -Wall -Wextra -Wpedantic practice/파일.cpp -o .build/파일
```

## 학습 루트

| 단계 | 문서 | 핵심 질문 | 예상 시간 |
| --- | --- | --- | --- |
| 0 | 이 문서의 진단 질문 | 지금 난수에 대해 무엇을 알고 있는가? | 10분 |
| 1 | [STEP 01 — `rand()`에서 `<random>`으로](STEP_01.md) | 엔진·분포·시드는 각각 무슨 일을 하는가? | 40분 |
| 2 | [STEP 02 — 메르센 소수와 두 엔진](STEP_02.md) | `minstd`와 `mt19937`은 어떻게 수를 만드는가? | 50분 |
| 3 | [STEP 03 — 엔진 계보와 속도·품질 측정](STEP_03.md) | 빠름과 강함은 같은 축인가? | 40분 |
| 4 | [STEP 04 — 시드와 재현성](STEP_04.md) | 무엇이 같으면 같은 번호가 나오는가? | 40분 |
| 5 | [STEP 05 — 중복 없는 6개와 당첨 판정](STEP_05.md) | 불변식을 클래스로 어떻게 지키는가? 확률은 몇인가? | 60분 |
| 6 | [STEP 06 — 인터페이스, 템플릿 어댑터, 팩토리](STEP_06.md) | 새 엔진을 추가할 때 어디만 고치면 되는가? | 60분 |

각 STEP은 **개념 → 작은 완성 예제 → 완성 코드에서 읽을 곳 → 실습 과제 → 확인 질문** 순서입니다. 작은 예제와 과제는 `practice/`에서 하고, 완성 코드를 직접 고치는 과제는 STEP 06에만 있습니다(고치기 전에 `make test`가 통과하는지 먼저 확인).

## 0단계 — 시작 전 진단 질문

정답보다 현재 이해를 드러내는 것이 목적입니다. 두세 문장씩 답해 주세요.

1. `rand() % 45 + 1`로 로또 번호를 뽑으면 어떤 문제가 생길 수 있나요?
2. "의사난수(pseudo random)"의 "의사"는 무슨 뜻인가요? 같은 프로그램을 두 번 실행했을 때 같은 수가 나오는 것은 장점인가요, 단점인가요?
3. 메르센 소수라는 말을 들어 본 적이 있다면, 무엇이라고 알고 있나요?
4. 1~45에서 서로 다른 6개를 뽑는 방법을 두 가지 떠올려 보세요.

## 진행 기록

- [ ] 0단계 진단 답변
- [ ] STEP 01 주사위 빈도 실험, `rand() %` 편향 계산
- [ ] STEP 02 손으로 만든 LCG가 `std::minstd_rand0`와 일치
- [ ] STEP 03 `make bench` 결과표와 예측 비교 기록
- [ ] STEP 04 시드 실험 3가지
- [ ] STEP 05 `std::shuffle` 판본 구현, 확률 손계산, 시뮬레이션 비교
- [ ] STEP 06 `ranlux48_base` 엔진 추가와 테스트

피드백은 오류의 원인 → 최소 힌트 → 필요한 작은 예제 순서로 드립니다. 과제 결과나 답을 이 문서의 체크리스트 아래에 적어 두시면 다음 리뷰에서 함께 확인합니다.

## 다음 학습 후보 (오늘 범위 밖)

- `std::normal_distribution`, `std::discrete_distribution` 등 다른 분포
- 암호학적으로 안전한 난수(OS API, 라이브러리)와 `<random>`의 경계
- `NumberSource`를 표준 UniformRandomBitGenerator 요구사항에 맞춰 `std::shuffle`에 직접 넘기기
