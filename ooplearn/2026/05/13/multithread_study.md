# multithread.cpp 초보자용 학습 가이드

이 문서는 `multithread.cpp`를 처음 보는 분이 `std::thread`, `std::mutex`, `chrono`, `namespace {}`를 한 번에 이해할 수 있도록 아주 천천히 설명하는 자료입니다.

---

## 1. 이 예제가 무엇을 보여 주는가

이 프로그램은 다음을 보여 줍니다.

- 여러 개의 스레드를 동시에 실행하는 방법
- 여러 스레드가 같은 값을 건드릴 때 왜 문제가 생기는지
- `std::mutex`와 `std::condition_variable`로 비동기 로깅을 어떻게 만드는지
- 출력이 왜 섞일 수 있는지
- `std::chrono::milliseconds`와 `sleep_for()`가 왜 필요한지
- `namespace {}`가 왜 들어가는지

즉, 이 코드는 “멀티스레드의 가장 기본 형태”를 연습하기 위한 예제입니다.

---

## 2. 먼저 가장 헷갈리기 쉬운 부분

### `std::mutex`는 어떤 객체에 자동으로 붙지 않습니다

많이 헷갈리는 지점이 여기입니다.

```cpp
std::mutex log_mutex;
```

이 한 줄은 단지 **뮤텍스 객체 하나를 만든 것**일 뿐입니다.  
이 뮤텍스가 자동으로 어떤 대상에 연결되는 것은 아닙니다.

즉, 아래처럼 생각하면 됩니다.

- `log_mutex` = 잠금 장치 1개
- `log_queue` = 스레드들이 메시지를 넣는 대기열
- 둘의 연결은 코드에서 “직접 함께 사용”할 때 생깁니다

예를 들어 이 코드에서는 아래처럼 씁니다.

```cpp
{
    std::lock_guard<std::mutex> lock(log_mutex);
    log_queue.push("...");
}
```

여기서 의미는 다음과 같습니다.

1. `log_mutex`를 잠근다.
2. 잠금이 잡힌 동안 `log_queue`에 메시지를 넣는다.
3. 블록이 끝나면 자동으로 잠금이 풀린다.

즉, **뮤텍스는 객체에 귀속되는 것이 아니라, 코드가 “이 부분은 같이 쓰면 안 된다”라고 정해 놓은 구간을 보호하는 도구**입니다.

---

## 3. `namespace {}`는 무엇인가

### 아주 간단히 말하면

```cpp
namespace {
    ...
}
```

이 형태는 **이 파일 안에서만 쓰는 이름들**을 만들기 위한 방법입니다.

이름이 길게 겹치는 것을 막고, 다른 `.cpp` 파일에서 잘못 접근하는 것도 막아 줍니다.

### 왜 쓰는가

이 예제의 `log_mutex`, `log_cv`, `log_queue`, `counter_mutex`, `shared_counter`, `worker()`, `logger_thread()`는 이 파일 내부에서만 필요합니다.

그래서 다음 같은 의도가 있습니다.

- 다른 파일에서 이 변수들을 직접 쓰지 못하게 하고 싶다
- 이 예제 파일 내부에서만 보이게 하고 싶다
- 전역 이름 충돌을 줄이고 싶다

### 비유

`namespace {}`는 “이 방 안에서만 쓰는 물건”을 넣어 두는 상자라고 생각하면 됩니다.

- 문이 열려 있는 공용 창고 = 이름이 외부에도 보임
- 문이 없는 비공개 방 = 이 파일 안에서만 보임

### 이 코드에서의 역할

```cpp
namespace {
    std::mutex log_mutex;
    std::mutex counter_mutex;
    int shared_counter = 0;

    void worker(int worker_id, int steps) { ... }
}
```

이렇게 두면 위 변수와 함수는 **현재 소스 파일 내부 전용**이 됩니다.

### 꼭 기억할 점

- `namespace {}`는 멀티스레드용 문법이 아닙니다.
- 단지 “이 파일 전용 이름”을 만들기 위한 문법입니다.
- 스레드 안전성과는 별개입니다.

---

## 4. `std::thread`를 초보자 관점에서 이해하기

### 스레드란 무엇인가

스레드는 프로그램 안에서 동시에 움직이는 실행 흐름입니다.

보통 `main()`은 하나의 일만 합니다.  
하지만 스레드를 만들면 `main()` 옆에서 다른 작업도 동시에 진행할 수 있습니다.

### 가장 작은 예제

```cpp
#include <iostream>
#include <thread>

void hello() {
    std::cout << "hello from thread\n";
}

int main() {
    std::thread t(hello);
    t.join();
}
```

이 예제에서:

- `std::thread t(hello);`는 `hello()`를 새 스레드에서 실행합니다.
- `t.join();`은 그 스레드가 끝날 때까지 기다립니다.

### 인자를 넘기는 예제

```cpp
void print_number(int n) {
    std::cout << n << '\n';
}

int main() {
    std::thread t(print_number, 3);
    t.join();
}
```

함수 뒤에 인자를 순서대로 적으면 됩니다.

### 람다를 사용하는 예제

```cpp
std::thread t([] {
    std::cout << "thread running\n";
});
t.join();
```

### 이 예제에서는 어떻게 쓰는가

현재 코드에서는 여러 스레드를 반복해서 만듭니다.

```cpp
threads.emplace_back(worker, worker_id + 1, steps_per_worker);
```

이 뜻은 다음과 같습니다.

- `worker` 함수를 새 스레드에서 실행한다
- 첫 번째 인자로 `worker_id + 1`을 넣는다
- 두 번째 인자로 `steps_per_worker`를 넣는다

### `join()`이 왜 필요한가

스레드는 `main()`과 별도로 움직입니다.  
그러므로 `main()`이 먼저 끝나 버리면 스레드가 끝나기 전에 프로그램 자체가 종료될 수 있습니다.

그래서 이 코드에서는:

```cpp
for (std::thread& thread : threads) {
    thread.join();
}
```

모든 스레드가 종료될 때까지 기다립니다.

---

## 5. `std::mutex`를 아주 기초부터 이해하기

### 왜 필요한가

여러 스레드가 같은 변수를 동시에 바꾸면 값이 꼬일 수 있습니다.

예를 들어 아래 코드는 겉으로는 단순합니다.

```cpp
shared_counter = shared_counter + 1;
```

하지만 이 연산은 사실 여러 단계입니다.

1. 현재 값을 읽는다
2. 1을 더한다
3. 다시 저장한다

두 스레드가 동시에 이 일을 하면, 한 스레드의 증가가 다른 스레드에 덮여서 사라질 수 있습니다.

이런 문제를 **data race**라고 합니다.

### `mutex`의 역할

`std::mutex`는 한 번에 하나의 스레드만 들어올 수 있게 하는 문 잠금 장치입니다.

기본 형태는 이렇게 생겼습니다.

```cpp
std::mutex m;

m.lock();
// 공유 데이터 사용
m.unlock();
```

하지만 이 방식은 초보자에게 위험합니다.

- 중간에 예외가 나면 `unlock()`을 놓칠 수 있습니다.
- return을 먼저 해 버리면 잠금이 풀리지 않을 수 있습니다.

그래서 보통은 `std::lock_guard`를 씁니다.

### `std::lock_guard`의 기본 형태

```cpp
{
    std::lock_guard<std::mutex> lock(m);
    // 이 구간은 한 번에 한 스레드만 들어올 수 있음
}
```

이 방식의 장점은:

- 블록에 들어가면 자동으로 잠김
- 블록을 벗어나면 자동으로 풀림
- 실수하기 어려움

### 아주 작은 실제 예시

```cpp
#include <mutex>

std::mutex m;
int value = 0;

void add_one() {
    std::lock_guard<std::mutex> lock(m);
    ++value;
}
```

여러 스레드가 동시에 `add_one()`을 호출해도 `value`가 안전하게 증가합니다.

---

## 6. 이 코드에서 동기화가 실제로 쓰이는 방식

이 예제에는 카운터용 뮤텍스 1개와 로깅용 뮤텍스 1개가 있습니다.

### 1) `counter_mutex`

```cpp
std::lock_guard<std::mutex> lock(counter_mutex);
current_value = ++shared_counter;
```

이 부분은 `shared_counter`를 보호합니다.

즉, 여러 스레드가 동시에 카운터를 증가시키지 못하게 막습니다.

### 2) `log_mutex`와 `log_queue`

```cpp
std::lock_guard<std::mutex> lock(log_mutex);
log_queue.push(message);
```

이 부분은 **메시지를 대기열에 넣는 작업**을 보호합니다.

실제 출력은 worker 스레드가 아니라 `logger_thread()`가 담당합니다.

### 중요한 점

다시 한 번 강조하면, `std::mutex`가 자동으로 어떤 객체에 붙는 것은 아닙니다.  
이 코드에서는 `log_mutex`가 `log_queue`를 보호하고, 별도의 로거 스레드가 `std::cout`을 사용합니다.

즉, 출력의 직렬화는 “출력 mutex”가 아니라 “단 하나의 로거 스레드”로 해결합니다.

### 3) `log_cv`와 `log_finished`

```cpp
log_cv.wait(lock, [] { return log_finished || !log_queue.empty(); });
```

이 부분은 로거 스레드가 할 일이 없을 때 잠들어 있다가, 새 메시지가 오면 깨어나게 만듭니다.

- `log_cv`는 조건이 바뀌었음을 알리는 장치입니다.
- `log_finished`는 더 이상 들어올 메시지가 없음을 알려 주는 종료 신호입니다.

이 조합 덕분에 로거 스레드는 바쁘게 반복하지 않고, 필요할 때만 깨어납니다.

---

## 7. `chrono`와 `sleep_for()`는 무엇을 하는가

### `chrono`의 역할

`<chrono>`는 시간을 표현하는 도구입니다.

이 코드에서는 다음처럼 사용합니다.

```cpp
std::this_thread::sleep_for(std::chrono::milliseconds(50 + worker_id * 10));
```

### 뜻을 풀어 쓰면

- 현재 스레드를 잠시 멈춘다
- 멈추는 시간은 밀리초 단위다
- 스레드마다 약간씩 다른 시간으로 쉰다

### 왜 일부러 쉬는가

스레드는 너무 빨라서 눈으로 보면 순서를 파악하기 어렵습니다.

그래서 일부러 잠깐 멈추게 하면:

- 스레드가 섞여 실행되는 모습
- 출력 순서가 고정되지 않는 모습

을 관찰하기 쉬워집니다.

---

## 7-1. 비동기 로깅이 무엇인가

### 핵심 아이디어

worker 스레드는 직접 화면에 출력하지 않고, **로그 메시지만 큐에 넣습니다**.  
실제 출력은 **전용 로거 스레드 1개**가 담당합니다.

### 왜 더 나은가

- worker 스레드가 `std::cout`을 직접 잡고 기다릴 일이 줄어듭니다.
- 출력 관련 작업이 한 군데로 모입니다.
- 로그 순서를 관리하기 쉬워집니다.

### 이 예제의 흐름

1. worker 스레드가 문자열 메시지를 만듭니다.
2. 그 문자열을 `log_queue`에 넣습니다.
3. `logger_thread()`가 큐에서 메시지를 꺼냅니다.
4. `logger_thread()`만 `std::cout`을 사용합니다.

### 아주 단순한 그림

```text
worker threads -> log_queue -> logger_thread -> std::cout
```

### 이 구조의 장점과 한계

- 장점: worker 스레드가 출력 때문에 오래 막히지 않습니다.
- 한계: 로그가 많으면 큐 관리 비용은 여전히 존재합니다.
- 실제 실무에서는 이 패턴을 더 발전시켜 파일 출력, 레벨 필터링, 버퍼링을 붙입니다.

---

## 8. 이 예제 코드의 전체 동작 순서

1. `main()`이 스레드 4개를 만듭니다.
2. 각 스레드는 `worker()`를 실행합니다.
3. `worker()`는 잠깐 쉬고, 카운터를 1 증가시키고, 결과를 출력합니다.
4. 카운터 증가 구간은 `counter_mutex`가 보호합니다.
5. 로그 메시지는 `log_queue`에 들어갑니다.
6. `logger_thread()`가 메시지를 하나씩 꺼내서 출력합니다.
7. `main()`은 모든 worker 스레드를 `join()`한 뒤, 종료 신호를 보내고 로거 스레드도 기다립니다.
8. 마지막에 최종 카운터를 출력합니다.

---

## 9. 코드의 핵심 부분을 다시 읽는 법

### 전역처럼 보이는 것들

```cpp
namespace {
    std::mutex log_mutex;
    std::mutex counter_mutex;
    int shared_counter = 0;
}
```

이것들은 전역처럼 보이지만, 실제로는 **이 파일 내부 전용**입니다.

### 스레드 함수

```cpp
void worker(int worker_id, int steps)
```

각 스레드가 반복적으로 수행할 일을 담고 있습니다.

### 증가 부분

```cpp
{
    std::lock_guard<std::mutex> lock(counter_mutex);
    current_value = ++shared_counter;
}
```

이 블록은 카운터를 안전하게 증가시킵니다.

### 로깅 부분

```cpp
{
    std::lock_guard<std::mutex> lock(log_mutex);
    log_queue.push(...);
}
```

이 블록은 메시지를 안전하게 큐에 넣습니다. 실제 출력은 로거 스레드가 담당합니다.

---

## 10. 빌드 방법

```bash
g++ -std=c++17 -pthread multithread.cpp -o multithread
```

## 11. 실행 방법

```bash
./multithread
```

---

## 12. 실행하면서 봐야 할 것

- 출력 순서는 매번 달라질 수 있습니다.
- 마지막 `shared_counter` 값은 기대값과 같아야 합니다.
- 스레드는 동시에 움직이므로 출력 순서를 외우려 하지 말고, “왜 순서가 달라질 수 있는지”를 이해하는 것이 중요합니다.
- worker 스레드는 직접 출력하지 않고, 로거 스레드가 메시지를 모아서 출력합니다.

---

## 13. 자주 하는 실수

- `join()`을 빼먹는다
- 공유 변수에 mutex 없이 접근한다
- worker 스레드가 `std::cout`을 직접 사용하도록 바꿨을 때 로그가 섞일 수 있다는 점을 잊는다
- `lock()`과 `unlock()`을 직접 관리하다가 실수한다
- `namespace {}`를 멀티스레드 문법으로 오해한다

---

## 14. 초보자용 연습

아래 순서로 실험해 보면 이해가 훨씬 쉬워집니다.

1. `worker_count`를 2로 바꿔 보기
2. `steps_per_worker`를 1로 바꿔 보기
3. `sleep_for()`를 지워 보기
4. `logger_thread()`를 잠시 꺼 보고 어떤 문제가 생기는지 보기
5. `counter_mutex`를 제거하고 왜 위험한지 생각해 보기
6. `shared_counter`를 `std::atomic<int>`로 바꿔 보기

---

## 15. 이 예제를 한 문장으로 요약하면

`std::thread`로 여러 작업을 동시에 돌리고, `std::mutex`와 `std::condition_variable`로 비동기 로깅과 공유 데이터를 안전하게 다루는 기본적인 C++ 멀티스레드 예제입니다.
