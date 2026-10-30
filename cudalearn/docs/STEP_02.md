# STEP 02 — 디바이스 메모리와 벡터 덧셈

## 학습 목표와 시작 전 확인

- CPU 메모리(호스트)와 GPU 메모리(디바이스)가 **서로 다른 공간**이라는 것을 이해합니다.
- `cudaMalloc` → `cudaMemcpy`(호스트→디바이스) → 커널 → `cudaMemcpy`(디바이스→호스트) → `cudaFree`의 기본 흐름을 직접 작성합니다.
- GPU 결과를 CPU에서 계산한 값과 비교해 검증하는 습관을 들입니다.

시작 조건:

- STEP 01 채점에서 보완하기로 한 항목(실험 A 기록, 확인 질문 1·3)을 정리해 두세요.
- VS Code에서 자동완성을 받을 때 `#include <__clang_cuda_...>` 같은 줄이 생기지 않았는지 확인하세요. 이런 줄은 Colab의 nvcc에서 컴파일 오류를 냅니다(STEP 01에서 겪은 문제).
- `.cu` 파일에 `#include <vector>`를 넣으면, VS Code(clangd)가 `no type named '_Tp_alloc_type'` 같은 오류 2개를 표시합니다. 로컬 clangd 23과 CUDA 13 헤더 사이의 도구 문제이고, **nvcc 컴파일에는 영향이 없습니다.** 이 두 오류는 일단 무시하고 진행하세요.

## 1. 핵심 개념

T4 같은 GPU는 자기 전용 메모리를 가지고 있습니다. CPU의 변수와 GPU의 변수는 다른 칩의 다른 메모리에 있으므로, 데이터를 쓰려면 명시적으로 옮겨야 합니다.

```
 호스트 (CPU, 일반 메모리)                 디바이스 (GPU 메모리)
 ┌──────────────────────┐   cudaMemcpy   ┌──────────────────────┐
 │ std::vector<float>   │ ─────────────▶ │ float* d_data        │
 │ h_data               │  HostToDevice  │ (cudaMalloc로 할당)  │
 │                      │ ◀───────────── │   ▲ 커널이 읽고 씀   │
 └──────────────────────┘  DeviceToHost  └──────────────────────┘
```

| API | 하는 일 | C++에서 닮은 것 |
| --- | --- | --- |
| `cudaMalloc(&ptr, bytes)` | 디바이스 메모리를 `bytes`만큼 할당하고 그 주소를 `ptr`에 씁니다. | `new` / `malloc` |
| `cudaMemcpy(dst, src, bytes, kind)` | `src`에서 `dst`로 `bytes`만큼 복사합니다. `kind`로 방향을 알려 줍니다. | `std::memcpy` (목적지가 먼저인 순서도 같습니다) |
| `cudaFree(ptr)` | `cudaMalloc`으로 할당한 메모리를 해제합니다. | `delete` / `free` |

주의할 점 네 가지:

1. **포인터 타입만으로는 호스트·디바이스를 구분할 수 없습니다.** 둘 다 `float*`입니다. 그래서 관례로 이름 앞에 `h_`(host), `d_`(device)를 붙입니다. 디바이스 포인터는 커널에 넘기거나 `cudaMemcpy`, `cudaFree`에만 쓰고, 호스트 코드에서 `d_data[0]`처럼 직접 읽으면 안 됩니다.
2. **크기는 원소 수가 아니라 바이트 수입니다.** `n * sizeof(float)`처럼 계산합니다.
3. **`cudaMemcpy`는 순서를 지킵니다.** 커널을 실행한 뒤 호출한 `cudaMemcpy`는 그 커널이 끝난 다음에 복사를 시작하고, 복사가 끝날 때까지 호스트를 기다리게 합니다.
4. **할당한 것은 모든 경로에서 해제해야 합니다.** 중간에 오류로 `return`하는 경로에서도 `cudaFree`를 빠뜨리면 GPU 메모리가 새어 나갑니다.

`cudaMalloc`의 첫 인자로 `&d_data`(포인터의 주소)를 넘기는 이유는 함수가 이 포인터 변수에 할당한 주소를 **써 넣어야** 하기 때문입니다. 반환값은 오류 코드(`cudaError_t`)를 돌려주는 데 쓰입니다. C++의 출력 매개변수(out parameter)와 같은 방식입니다.

## 2. 작은 완성 예제

원소 10개를 GPU에서 2배로 만드는 예제입니다. `src/step02_scale_demo.cu`로 저장합니다.

```cpp
#include <cstdio>
#include <vector>

// 각 스레드가 원소 하나를 맡아 factor배 합니다.
__global__ void scale(float* data, float factor, int n) {
    int i = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
    if (i < n) {
        data[i] *= factor;
    }
}

// 실패하면 무엇이 실패했는지 출력하고 false를 돌려줍니다. STEP 04에서 더 깔끔하게 바꿉니다.
bool ok(cudaError_t err, const char* what) {
    if (err != cudaSuccess) {
        std::printf("%s 실패: %s\n", what, cudaGetErrorString(err));
        return false;
    }
    return true;
}

int main() {
    constexpr int n = 10;
    constexpr size_t bytes = n * sizeof(float);

    // 1) 호스트 메모리: 평소처럼 std::vector를 씁니다.
    std::vector<float> h_data(n);
    for (size_t i = 0; i < h_data.size(); ++i) {
        h_data[i] = static_cast<float>(i);
    }

    // 2) 디바이스 메모리 할당: d_data에는 GPU 메모리 주소가 담깁니다.
    float* d_data = nullptr;
    if (!ok(cudaMalloc(&d_data, bytes), "cudaMalloc")) {
        return 1;
    }

    // 3) 호스트 → 디바이스 복사 (목적지, 원본, 바이트 수, 방향)
    if (!ok(cudaMemcpy(d_data, h_data.data(), bytes, cudaMemcpyHostToDevice), "H2D 복사")) {
        cudaFree(d_data);
        return 1;
    }

    // 4) 커널 실행: 커널에는 디바이스 포인터를 넘깁니다.
    const int threadsPerBlock = 256;
    const int blocks = (n + threadsPerBlock - 1) / threadsPerBlock;
    scale<<<blocks, threadsPerBlock>>>(d_data, 2.0f, n);
    if (!ok(cudaGetLastError(), "커널 실행")) {
        cudaFree(d_data);
        return 1;
    }

    // 5) 디바이스 → 호스트 복사: 앞의 커널이 끝난 뒤에 복사가 시작됩니다.
    if (!ok(cudaMemcpy(h_data.data(), d_data, bytes, cudaMemcpyDeviceToHost), "D2H 복사")) {
        cudaFree(d_data);
        return 1;
    }

    // 6) 해제
    cudaFree(d_data);

    for (float x : h_data) {
        std::printf("%g ", static_cast<double>(x));
    }
    std::printf("\n");
    return 0;
}
```

- `h_data.data()`는 `std::vector` 내부 배열의 시작 주소(호스트 포인터)입니다. `cudaMemcpy`에는 이 주소를 넘깁니다.
- `cudaMalloc(&d_data, bytes)`처럼 `float**`을 그대로 넘길 수 있는 것은 CUDA 런타임이 C++용 템플릿 오버로드를 제공하기 때문입니다. C 스타일로는 `cudaMalloc(reinterpret_cast<void**>(&d_data), bytes)`라고 씁니다.
- `int i = static_cast<int>(...)`: 내장 변수는 `unsigned int`라서, 그대로 `int`에 넣으면 상위 폴더 빌드 설정의 `-Wsign-conversion` 경고가 납니다. 변환을 명시해서 의도를 드러냅니다.
- 오류가 날 때마다 `cudaFree`를 반복해서 쓰는 것이 번거롭다는 점을 기억해 두세요. STEP 04에서 C++ RAII로 해결합니다.

예상 출력:

```
0 2 4 6 8 10 12 14 16 18
```

## 3. Colab에서 실행하기

STEP 01의 3절과 같은 순서입니다. 세션 하나로 예제와 과제를 모두 실행한 뒤 마지막에 한 번만 종료하면 됩니다.

```bash
colab new -s cuda --gpu T4

colab upload -s cuda src/step02_scale_demo.cu /content/scale_demo.cu
echo '!nvcc -arch=sm_75 -o /content/scale_demo /content/scale_demo.cu && /content/scale_demo' \
  | colab exec -s cuda --timeout 120

# 과제 파일도 같은 방식으로: 파일 이름만 바꿉니다.
colab upload -s cuda src/step02_vector_add.cu /content/vector_add.cu
echo '!nvcc -arch=sm_75 -o /content/vector_add /content/vector_add.cu && /content/vector_add' \
  | colab exec -s cuda --timeout 120

colab stop -s cuda
colab sessions
```

이 호스트에도 이제 nvcc 13.0이 있으므로, Colab에 올리기 전에 로컬에서 **컴파일 오류만** 먼저 확인할 수 있습니다. GPU가 없어서 실행은 Colab에서만 됩니다.

```bash
/usr/local/cuda-13.0/bin/nvcc -arch=sm_75 -o /tmp/vector_add src/step02_vector_add.cu
```

손으로 치는 명령이 STEP 01보다 늘었습니다. 어떤 부분이 반복되는지 눈여겨보세요. STEP 03에서 이 반복을 스크립트로 묶습니다.

## 4. 과제 — `src/step02_vector_add.cu`

`src/step02_vector_add.cu`를 새로 작성합니다. 위 예제를 복사해서 고쳐도 됩니다.

1. `n = 1'000'000`으로 정합니다. 256의 배수가 아니라는 점이 중요합니다.
2. 호스트에 `std::vector<float>` 세 개 `h_a`, `h_b`, `h_c`를 만들고 `h_a[i] = 0.5f * i`, `h_b[i] = 2.0f * i`로 채웁니다.
3. 커널 `vectorAdd(const float* a, const float* b, float* c, int n)`을 직접 작성합니다. 각 스레드가 `c[i] = a[i] + b[i]` 하나를 계산합니다.
4. 호스트 쪽 순서는 다음과 같습니다. 모든 CUDA 호출의 반환값을 검사합니다.
   - 디바이스 버퍼 세 개를 할당합니다.
   - `a`, `b`를 디바이스로 복사합니다.
   - 커널을 실행하고 `cudaGetLastError()`를 검사합니다.
   - `c`를 호스트로 복사합니다.
   - 버퍼 세 개를 **모두** 해제합니다. 중간에 실패한 경로에서도 해제해야 합니다.
5. CPU에서 `h_a[i] + h_b[i]`를 계산해 `h_c[i]`와 비교하고, 다르게 나온 원소 수를 셉니다. 아래를 출력합니다.
   - 블록 수
   - 불일치 개수
   - `h_c[0]`과 `h_c[n - 1]`: `%.1f`로 출력합니다. `%g`는 유효 숫자 6자리까지만 보여 줘서 값을 비교하기 어렵습니다.
6. 실행한 뒤, 아래 실험 결과를 파일 맨 위 주석에 짧게 적습니다. 실험마다 고친 부분은 원래대로 되돌린 뒤 다음 실험으로 넘어가세요.
   - 실험 A: 디바이스 → 호스트 복사(`h_c`로 가져오는 줄)를 지우면 검증 결과가 어떻게 되는가? 왜 그런가?
   - 실험 B: `main`에서 `d_c[0]`을 직접 `printf`로 출력해 보면 컴파일은 되는가? 실행하면 어떻게 되는가?
   - 실험 C: 커널의 `if (i < n)`을 지우면 불일치 개수와 오류 검사 결과는 각각 어떻게 나오는가? 이 실행에서 범위 밖에 쓰는 스레드는 몇 개인가?

이번 과제는 덧셈 한 번이라 CPU와 GPU가 같은 IEEE 754 규칙으로 같은 값을 내므로, `==`로 비교해도 됩니다. 연산이 여러 단계로 섞이는 계산은 결과가 미세하게 달라질 수 있어서 허용 오차로 비교합니다. 이 부분은 이후 단계에서 다룹니다.

완료 기준: 불일치 0개, `h_c[n - 1]`이 손으로 계산한 기대값과 일치하고, 실험 A~C의 관찰이 주석으로 남아 있으며, `colab sessions`에 남은 세션이 없습니다.

## 5. 확인 질문

1. `h_c[n - 1]`의 기대값을 실행하기 전에 손으로 계산해 보세요. 블록 수와, 마지막 블록에서 일을 하지 않는 스레드 수도 계산해 보세요.
2. 이번 과제에서는 `cudaDeviceSynchronize()`를 부르지 않았는데도 결과가 맞습니다. 1절의 개념을 근거로 이유를 설명해 보세요.
3. 실험 B와 1절의 주의점 1을 연결해 보세요. 호스트 포인터와 디바이스 포인터가 같은 `float*` 타입이라서 생기는 위험은 무엇이고, 오류 경로마다 `cudaFree`를 반복해야 했던 불편은 C++의 어떤 기법으로 줄일 수 있을까요?
4. `n = 1'000'000`일 때 호스트 → 디바이스, 디바이스 → 호스트 방향으로 각각 몇 바이트가 복사되나요? 커널이 하는 덧셈 횟수와 비교하면 어떤 생각이 드나요? (STEP 05에서 시간을 직접 재 봅니다.)
