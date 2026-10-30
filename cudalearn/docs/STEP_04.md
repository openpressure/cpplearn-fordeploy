# STEP 04 — 오류 처리와 RAII

## 학습 목표와 시작 전 확인

- CUDA 오류가 **언제, 어디서** 보고되는지 세 가지(호출 오류, 실행 설정 오류, 비동기 실행 오류)로 나눠 구분할 수 있게 됩니다.
- 실패한 호출의 식, 파일, 줄 번호를 함께 알려 주는 `CUDA_CHECK` 매크로를 만들어 씁니다.
- 디바이스 메모리를 C++ RAII 클래스로 감싸서, 어떤 경로로 함수를 빠져나가든 `cudaFree`가 자동으로 호출되게 합니다. STEP 02 확인 질문 3에서 답한 내용을 직접 구현하는 단계입니다.

시작 조건:

- STEP 03의 `make run`이 `OK`로 끝나야 합니다. `scripts/colab_run.sh` 맨 위의 실험 기록이 아직 `(미실행)`이라면 STEP 03 실험 A~C부터 마치고 기록해 두세요. 이번 단계의 실험은 모두 `make run`으로 실행합니다.
- 실험 중 일부는 일부러 실패하는 프로그램을 만듭니다. 그 경우 `make run`이 `FAIL`로 끝나는 것이 정상입니다.

## 1. 핵심 개념

### 오류가 보고되는 세 시점

| 종류 | 예 | 알 수 있는 곳 | 그 뒤의 상태 |
| --- | --- | --- | --- |
| 호출 오류 | `cudaMalloc`으로 1 TiB 요청 | 그 호출의 반환값 | 정상. 다음 호출은 영향을 받지 않습니다. |
| 실행 설정 오류 | `<<<1, 2048>>>` (블록당 한도 1024 초과) | 실행 직후 `cudaGetLastError()` | 정상. 커널은 시작되지 않았습니다. |
| 비동기 실행 오류 | 커널이 `nullptr`에 쓰기 | 다음 **동기화 지점** (`cudaDeviceSynchronize`, 블로킹 `cudaMemcpy` 등) | **끈적한(sticky) 오류.** 프로세스가 끝날 때까지 모든 CUDA 호출이 같은 오류를 돌려줍니다. |

- `<<<>>>`는 반환값이 없습니다. 실행 설정 오류는 런타임 내부의 "마지막 오류" 칸에 기록되고, `cudaGetLastError()`가 그 값을 꺼낸 뒤 칸을 `cudaSuccess`로 비웁니다. **호출 오류도 같은 칸에 기록됩니다.** 그래서 `cudaGetLastError()`가 돌려준 오류가 꼭 방금 실행한 커널의 오류라는 보장은 없습니다.
- 비동기 실행 오류는 커널이 GPU에서 **실행되는 도중**에 생깁니다. `<<<>>>`는 이미 반환했으므로, 호스트는 다음에 GPU를 기다리는 호출에서야 그 사실을 알게 됩니다. 오류를 보고한 줄과 오류를 일으킨 커널이 멀리 떨어져 있을 수 있다는 뜻입니다.
- 끈적한 오류가 나면 GPU 쪽 상태(컨텍스트)가 망가진 것으로 보고, 관계없는 `cudaMalloc`까지 실패합니다. 복구 방법은 프로세스를 끝내고 다시 실행하는 것뿐입니다.

학습 단계에서는 커널을 실행한 직후 두 가지를 모두 검사합니다. `cudaGetLastError()`로 실행 설정 오류를, `cudaDeviceSynchronize()`로 실행 중 오류를 잡으면 오류가 난 커널을 바로 특정할 수 있습니다. 동기화는 CPU가 GPU를 기다리게 만들므로, 시간을 재는 STEP 05에서는 이 비용을 다시 따져 봅니다.

### `CUDA_CHECK` — 왜 매크로인가

검사 로직은 함수로 쓰고, 매크로는 **호출한 자리의 정보**를 넘기는 일만 맡깁니다.

| 매크로에서만 되는 것 | 의미 |
| --- | --- |
| `#call` | 인자로 받은 식을 문자열로 바꿉니다. `CUDA_CHECK(cudaFree(p))` → `"cudaFree(p)"` |
| `__FILE__`, `__LINE__` | 매크로를 **쓴 자리**의 파일 이름과 줄 번호 |

주의할 점 두 가지:

1. **커널 실행을 매크로 인자로 넣지 마세요.** `CUDA_CHECK(f<<<a, b>>>(x))`는 괄호 밖의 쉼표 때문에 인자 두 개로 쪼개져 컴파일되지 않고, `<<<>>>`는 반환값도 없습니다. 실행은 그대로 쓰고 바로 다음 줄에서 `CUDA_CHECK(cudaGetLastError())`를 부릅니다.
2. **실패하면 예외를 던집니다.** `std::exit(1)`로 끝내면 지역 객체의 소멸자가 호출되지 않습니다. 예외는 스택을 되감으면서 소멸자를 호출하므로, 아래의 RAII 클래스와 잘 맞습니다. `main`은 `try`/`catch`로 메시지를 출력하고 1을 반환합니다.

### 디바이스 버퍼 RAII

STEP 02에서는 실패 경로마다 `cudaFree`를 반복했습니다. 생성자에서 `cudaMalloc`, 소멸자에서 `cudaFree`를 하는 클래스로 감싸면 `return`이든 예외든 스코프를 벗어날 때 해제됩니다.

- **복사는 금지합니다.** 복사를 허용하면 두 객체가 같은 디바이스 주소를 가지게 되고, 소멸자가 두 번 `cudaFree`합니다(이중 해제). 버퍼를 함수에서 반환하는 등 소유권을 넘겨야 할 때는 이동(move)을 추가하는데, 이번 단계에서는 필요하지 않습니다.
- **소멸자는 예외를 던지지 않습니다.** 끈적한 오류가 난 뒤에는 `cudaFree`도 실패하지만, 소멸자에서 던지면 이미 처리 중인 예외와 겹쳐 `std::terminate`로 프로그램이 즉시 끝납니다. 그래서 소멸자에서는 `cudaFree`의 반환값을 검사하지 않습니다.
- 생성자에서 `cudaMalloc`이 실패해 예외가 나면 객체가 완성되지 않은 것이므로 소멸자는 호출되지 않습니다. 해제할 메모리도 없으니 문제가 없습니다.

## 2. 작은 완성 예제

세 종류의 오류를 차례로 일으키고, 각 오류가 어디서 보고되는지 출력하는 예제입니다. `src/step04_error_demo.cu`로 저장합니다.

```cpp
#include <cstdio>
#include <stdexcept>
#include <string>

// 실패한 CUDA 호출의 위치와 이유를 담아 예외를 던집니다.
void cudaCheck(cudaError_t err, const char* expr, const char* file, int line) {
    if (err != cudaSuccess) {
        throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + expr +
                                 " -> " + cudaGetErrorName(err) + " (" + cudaGetErrorString(err) + ")");
    }
}

// 매크로는 식 문자열(#call)과 이 매크로를 쓴 자리의 파일·줄 번호를 넘기는 일만 합니다.
#define CUDA_CHECK(call) cudaCheck((call), #call, __FILE__, __LINE__)

// 디바이스 메모리를 소유하는 RAII 래퍼: 생성자에서 할당하고 소멸자에서 해제합니다.
template <typename T>
class DeviceBuffer {
public:
    explicit DeviceBuffer(size_t count) : count_(count) {
        CUDA_CHECK(cudaMalloc(&ptr_, count * sizeof(T)));
    }
    ~DeviceBuffer() {
        cudaFree(ptr_);  // 소멸자는 예외를 던지면 안 되므로 결과를 검사하지 않습니다.
    }
    // 복사하면 두 객체가 같은 주소를 해제하게 되므로 금지합니다.
    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    T* get() const { return ptr_; }
    size_t size() const { return count_; }
    size_t bytes() const { return count_ * sizeof(T); }

private:
    T* ptr_ = nullptr;
    size_t count_ = 0;
};

__global__ void fill(int* data, int value, int n) {
    int i = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
    if (i < n) {
        data[i] = value;
    }
}

constexpr int n = 256;

// 1) 호출 오류: 1 TiB는 T4(16 GB)에 할당할 수 없습니다.
void allocTooLarge() {
    DeviceBuffer<char> huge(size_t{1} << 40);
}

// 2) 실행 설정 오류: 블록당 스레드 한도(1024)를 넘겨서 커널이 시작되지 않습니다.
void badLaunchConfig() {
    DeviceBuffer<int> buf(n);
    fill<<<1, 2048>>>(buf.get(), 1, n);
    CUDA_CHECK(cudaGetLastError());
}

// 3) 비동기 실행 오류: 커널은 시작되었지만, 실행 중에 nullptr에 씁니다.
void illegalAccess() {
    fill<<<1, n>>>(nullptr, 1, n);
    CUDA_CHECK(cudaGetLastError());
    std::printf("   실행 직후 cudaGetLastError: 통과\n");
    CUDA_CHECK(cudaDeviceSynchronize());
}

// 4) 3)은 끈적한 오류라서, 관계없는 다음 할당도 실패합니다.
void allocAfterStickyError() {
    DeviceBuffer<int> buf(n);
}

// 시도 하나를 실행하고, 예외가 나면 메시지만 출력한 뒤 다음으로 넘어갑니다.
void attempt(const char* title, void (*step)()) {
    std::printf("== %s\n", title);
    try {
        step();
        std::printf("   성공\n");
    } catch (const std::exception& e) {
        std::printf("   %s\n", e.what());
    }
}

int main() {
    attempt("1) 너무 큰 할당", allocTooLarge);
    attempt("2) 잘못된 실행 설정", badLaunchConfig);
    attempt("3) 잘못된 메모리 접근", illegalAccess);
    attempt("4) 그 다음 할당", allocAfterStickyError);
    return 0;
}
```

- `cudaGetErrorName`은 `cudaErrorIllegalAddress` 같은 열거자 이름을, `cudaGetErrorString`은 사람이 읽는 설명을 돌려줍니다. 이름은 문서나 검색에서 찾기 쉽습니다.
- 2)에서 `buf`는 예외가 `badLaunchConfig` 밖으로 나가는 동안 소멸자가 호출되어 해제됩니다. `cudaFree`를 한 줄도 쓰지 않았다는 점을 확인하세요.
- `std::to_string`, `std::runtime_error`는 호스트 코드에서만 씁니다. 커널 안에서는 예외를 던질 수 없습니다.
- 예외를 잡아서 계속 진행하는 `attempt`는 데모용입니다. 실제 프로그램에서는 `main`에서 한 번 잡고 끝냅니다(과제 참고).

실행 (STEP 03에서 만든 타깃을 씁니다):

```bash
make check SRC=src/step04_error_demo.cu    # 로컬에서 컴파일 오류부터 거릅니다
make up
make run FILE=src/step04_error_demo.cu
```

과제까지 같은 세션에서 실행한 뒤 마지막에 `make down`을 실행합니다.

예상 출력 (줄 번호는 위 코드를 그대로 저장했을 때 기준입니다):

```
== 1) 너무 큰 할당
   /content/step04_error_demo.cu:21: cudaMalloc(&ptr_, count * sizeof(T)) -> cudaErrorMemoryAllocation (out of memory)
== 2) 잘못된 실행 설정
   /content/step04_error_demo.cu:57: cudaGetLastError() -> cudaErrorInvalidConfiguration (invalid configuration argument)
== 3) 잘못된 메모리 접근
   실행 직후 cudaGetLastError: 통과
   /content/step04_error_demo.cu:65: cudaDeviceSynchronize() -> cudaErrorIllegalAddress (an illegal memory access was encountered)
== 4) 그 다음 할당
   /content/step04_error_demo.cu:21: cudaMalloc(&ptr_, count * sizeof(T)) -> cudaErrorIllegalAddress (an illegal memory access was encountered)
OK: src/step04_error_demo.cu
```

- 데모는 오류를 일부러 일으키지만 `main`은 0을 반환하므로 `make run`은 `OK`로 끝납니다.
- 3)에서 "실행 직후 ... 통과"가 먼저 찍히는 것이 핵심입니다. 드물게 커널이 이미 실패한 뒤라면 `cudaGetLastError()`에서 먼저 보고될 수도 있지만, 그것에 기대서는 안 됩니다.
- 1)과 2) 뒤의 시도는 정상적으로 진행되었고, 3) 뒤의 4)는 같은 오류로 실패했습니다. 1절 표의 "그 뒤의 상태" 열과 비교해 보세요.

## 3. 과제 — `src/step04_vector_add_raii.cu`

STEP 02의 `src/step02_vector_add.cu`는 그대로 두고, 복사해서 `src/step04_vector_add_raii.cu`를 만듭니다. 계산 내용은 같고, 오류 처리와 메모리 관리만 바꿉니다.

1. 예제의 `cudaCheck`, `CUDA_CHECK`, `DeviceBuffer`를 가져오고, STEP 02의 `ok()` 함수는 지웁니다.
2. `DeviceBuffer`에 멤버 함수 두 개를 추가합니다. 둘 다 크기를 바이트가 아니라 **원소 수**로 비교합니다.
   - `void upload(const std::vector<T>& src)`: `src.size()`가 `size()`와 다르면 `std::invalid_argument`를 던지고, 같으면 호스트 → 디바이스로 복사합니다.
   - `void download(std::vector<T>& dst) const`: 같은 방식으로 크기를 검사하고 디바이스 → 호스트로 복사합니다.
   - 복사 호출은 `CUDA_CHECK`로 감쌉니다. `std::invalid_argument`는 `<stdexcept>`에 있습니다.
3. `main`의 본문을 `try` 블록으로 감싸고 다음 순서로 작성합니다.
   - 호스트 벡터 세 개를 STEP 02와 같이 채웁니다.
   - `DeviceBuffer<float>` 세 개 `d_a`, `d_b`, `d_c`를 만듭니다.
   - `d_a.upload(h_a)`, `d_b.upload(h_b)`로 복사합니다.
   - 커널을 실행하고, 바로 다음에 `CUDA_CHECK(cudaGetLastError())`와 `CUDA_CHECK(cudaDeviceSynchronize())`를 차례로 부릅니다.
   - `d_c.download(h_c)`로 가져와서 STEP 02와 같은 검증과 출력을 합니다(블록 수, 불일치 개수, `h_c[0]`, `h_c[n - 1]`).
   - `catch (const std::exception& e)`에서 `e.what()`를 출력하고 1을 반환합니다.
4. 완성한 `main`에는 `cudaMalloc`, `cudaFree`, `cudaMemcpy`를 직접 부르는 줄이 하나도 없어야 합니다.
5. 실행한 뒤, 아래 실험 결과를 파일 맨 위 주석에 짧게 적습니다. 실험마다 고친 부분은 원래대로 되돌립니다.
   - 실험 A: `d_b.upload(h_b);`를 `d_b.upload(std::vector<float>(10));`로 바꿉니다. 어떤 메시지로 끝나는가? 소멸자에 `std::printf("free %zu bytes\n", bytes());`를 임시로 넣고 다시 실행하면, `free`는 몇 번, 어떤 순서로 찍히는가? 버퍼를 만든 순서와 비교하세요.
   - 실험 B: 커널에 `d_c.get()` 대신 `nullptr`를 넘깁니다. 어느 줄의 검사에서 멈추는가? 그 상태에서 `CUDA_CHECK(cudaDeviceSynchronize())` 줄도 지우면 이번에는 어느 줄이 오류를 보고하는가?
   - 실험 C: `d_a`를 만든 다음 줄에 `DeviceBuffer<float> d_copy = d_a;`를 넣고 `make check SRC=src/step04_vector_add_raii.cu`를 실행합니다(로컬 컴파일만 하므로 Colab이 필요 없습니다). 컴파일러 메시지에서 핵심이 되는 한 줄은 무엇인가? 복사 생성자를 `delete`하지 않았다면 실행할 때 무슨 일이 생겼을까?

완료 기준: `make run FILE=src/step04_vector_add_raii.cu`가 불일치 0, `h_c[n - 1]`이 STEP 02와 같은 값으로 `OK`로 끝납니다. `main`에 CUDA 메모리 API 직접 호출이 없고, 실험 A~C의 관찰이 주석으로 남아 있으며, `make check-all`이 통과하고, 마지막 `make down`에서 `colab sessions`에 남은 세션이 없습니다.

## 4. 확인 질문

1. 예제 출력의 1)과 4)는 `allocTooLarge`나 `allocAfterStickyError`가 아니라 `DeviceBuffer` 생성자 안의 줄을 가리킵니다. 왜 그런가요? 이 방식에서 잃는 정보는 무엇인가요?
2. 예제에서 2)의 오류는 다음 시도에 영향을 주지 않았는데, 3)의 오류는 4)까지 실패하게 만들었습니다. "커널이 시작되었는가"를 기준으로 차이를 설명하고, STEP 01 확인 질문 3의 답과 연결해 보세요.
3. 예제 `main`에서 2) 줄을 주석 처리하고 실행하면, 3)의 "실행 직후" 검사에서는 무엇이 보고될까요? 실행 전에 1절의 "마지막 오류" 설명을 근거로 예측하고, 실행해서 확인해 보세요. 이 결과는 커널 실행 직후의 `cudaGetLastError()` 검사에 대해 무엇을 알려 주나요?
4. 실험 B에서 `cudaDeviceSynchronize()` 검사를 지워도 오류 자체는 보고되었습니다. STEP 02 확인 질문 2의 답을 근거로 이유를 설명해 보세요. 그렇다면 커널 직후의 `cudaDeviceSynchronize()` 검사는 무엇을 위해 두는 것인가요?
