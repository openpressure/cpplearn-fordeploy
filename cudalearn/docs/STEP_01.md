# STEP 01 — 첫 커널과 스레드 인덱스

## 학습 목표와 시작 전 확인

- CPU에서 GPU 함수(커널)를 실행하고, 결과가 나올 때까지 기다리는 흐름을 이해합니다.
- 수많은 스레드가 **같은 코드**를 실행하면서 각자 다른 데이터를 맡도록 해 주는 전역 인덱스 `blockIdx.x * blockDim.x + threadIdx.x`를 계산할 수 있게 됩니다.
- Colab GPU 세션을 직접 열고, 파일을 올리고, 컴파일·실행한 뒤 세션을 닫는 과정을 손으로 해 봅니다. 자동화는 STEP 03에서 합니다.

시작 조건: 터미널에서 `colab version`이 0.7.5 이상을 출력해야 합니다. 이 호스트에는 `nvcc`가 없으므로 `.cu` 파일은 여기서 **작성만** 하고 컴파일은 Colab에서 합니다.

## 1. 핵심 개념

C++ 프로그램 하나가 두 장치에서 나뉘어 실행됩니다.

- **호스트(host)**: CPU와 일반 메모리. `main`은 여기서 실행됩니다.
- **디바이스(device)**: GPU와 GPU 메모리. 커널은 여기서 실행됩니다.

`nvcc`는 `.cu` 파일에서 디바이스 코드를 골라 GPU용으로 컴파일하고, 나머지 호스트 코드는 일반 C++ 컴파일러(Colab에서는 g++)에 넘깁니다.

| 문법 | 의미 |
| --- | --- |
| `__global__ void f(...)` | 커널. 호스트가 호출하고 디바이스에서 실행됩니다. 반환형은 항상 `void`입니다. |
| `f<<<blocks, threads>>>(args)` | 스레드 `threads`개짜리 블록을 `blocks`개 만들어 `f`를 실행합니다. 스레드는 모두 `blocks * threads`개입니다. |
| `threadIdx.x` | 블록 안에서 이 스레드의 번호 (0 ~ `blockDim.x - 1`) |
| `blockIdx.x` | 그리드 안에서 이 블록의 번호 (0 ~ `gridDim.x - 1`) |
| `blockDim.x`, `gridDim.x` | 블록 하나의 스레드 수, 그리드 전체의 블록 수 |

전역 인덱스는 "앞선 블록들의 스레드 수 + 블록 안에서의 내 번호"입니다.

```
blocks = 3, threads = 4

blockIdx.x :    0           1           2
threadIdx.x: 0 1 2 3  |  0 1 2 3  |  0 1 2 3
전역 i     : 0 1 2 3  |  4 5 6 7  |  8 9 10 11
```

주의할 점 세 가지:

1. **스레드 수는 블록 크기의 배수로 올림됩니다.** n = 10을 블록 크기 4로 처리하려면 블록 3개(12 스레드)가 필요하고, 남는 스레드 10, 11은 `if (i < n)`으로 아무 일도 하지 않게 막아야 합니다.
2. **커널 실행은 비동기입니다.** `<<<>>>`는 GPU에 작업을 넣자마자 바로 반환합니다. `cudaDeviceSynchronize()`로 기다리지 않으면 `main`이 먼저 끝나 커널 출력이 사라질 수 있습니다.
3. **실행 설정 오류는 `cudaGetLastError()`로 확인합니다.** 블록 크기가 하드웨어 한도를 넘는 등 설정이 잘못되면 커널은 시작조차 되지 않습니다. 이 오류는 실행 직후 `cudaGetLastError()`로 확인합니다.

## 2. 작은 완성 예제

`src/step01_hello_kernel.cu`로 저장합니다.

```cpp
#include <cstdio>

// __global__: CPU(호스트)가 호출하고 GPU(디바이스)에서 실행되는 함수, 즉 커널입니다.
__global__ void hello(int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;  // 전체 그리드에서 이 스레드의 번호
    if (i < n) {
        printf("block %d, thread %d -> global %d\n", blockIdx.x, threadIdx.x, i);
    }
}

int main() {
    const int n = 10;
    const int threadsPerBlock = 4;
    const int blocks = (n + threadsPerBlock - 1) / threadsPerBlock;  // 올림 나눗셈: 3

    std::printf("launch: %d blocks x %d threads = %d threads (n = %d)\n",
                blocks, threadsPerBlock, blocks * threadsPerBlock, n);
    hello<<<blocks, threadsPerBlock>>>(n);

    // 실행 설정이 잘못되면 커널은 아예 시작되지 않고, 오류는 여기서 확인됩니다.
    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        std::printf("launch error: %s\n", cudaGetErrorString(err));
        return 1;
    }
    // 커널 실행은 비동기입니다. GPU 작업이 끝날 때까지 기다려야 printf 출력이 보장됩니다.
    err = cudaDeviceSynchronize();
    if (err != cudaSuccess) {
        std::printf("kernel error: %s\n", cudaGetErrorString(err));
        return 1;
    }
    std::printf("done\n");
    return 0;
}
```

- 커널 안에서는 `std::cout`을 쓸 수 없습니다. 디바이스 코드에서 쓸 수 있는 출력은 `printf`뿐입니다.
- `cudaMalloc`, `cudaGetLastError` 같은 런타임 API는 `nvcc`가 자동으로 포함하므로 별도의 `#include`가 없어도 됩니다.

## 3. Colab에서 수동으로 실행하기

`CPPLearn/cudalearn/` 폴더에서 아래 명령을 한 줄씩 실행하며 각 출력을 확인합니다. 세션 이름은 `cuda`로 정했습니다.

```bash
# 1) T4 GPU 세션을 만듭니다. 이 시점부터 컴퓨트 유닛이 소모됩니다.
colab new -s cuda --gpu T4
colab status -s cuda

# 2) 소스를 원격 /content/ 로 올립니다.
colab upload -s cuda src/step01_hello_kernel.cu /content/hello_kernel.cu
colab ls -s cuda /content

# 3) GPU와 컴파일러를 확인합니다.
echo '!nvidia-smi --query-gpu=name,compute_cap --format=csv' | colab exec -s cuda
echo '!nvcc --version' | colab exec -s cuda

# 4) 컴파일하고 실행합니다.
echo '!nvcc -arch=sm_75 -o /content/hello_kernel /content/hello_kernel.cu && /content/hello_kernel' \
  | colab exec -s cuda --timeout 120

# 5) 끝나면 반드시 세션을 닫고, 남은 세션이 없는지 확인합니다.
colab stop -s cuda
colab sessions
```

명령이 하는 일:

- `colab exec`는 원격 **Python(IPython) 커널**에 코드를 보냅니다. 맨 앞의 `!`는 IPython에서 "이 줄을 셸 명령으로 실행하라"는 뜻이라서, `nvcc`와 실행 파일을 원격 셸에서 돌릴 수 있습니다.
- `-arch=sm_75`는 T4(compute capability 7.5)용으로 GPU 코드를 만들라는 옵션입니다.
- 기본 `--timeout`은 30초입니다. `nvcc` 컴파일은 그보다 오래 걸릴 수 있으니 컴파일 명령에는 `--timeout 120`을 붙입니다.
- 소스를 고쳤다면 2)의 `upload`와 4)를 다시 실행하면 됩니다. 세션을 새로 만들 필요는 없습니다.

예상 출력 (2026-10-25 T4에서 확인):

```
launch: 3 blocks x 4 threads = 12 threads (n = 10)
block 2, thread 0 -> global 8
block 2, thread 1 -> global 9
block 1, thread 0 -> global 4
...
block 0, thread 3 -> global 3
done
```

**블록이 출력되는 순서는 실행할 때마다 달라질 수 있습니다.** GPU는 블록 실행 순서를 보장하지 않습니다. 전역 8~9 다음에 10, 11이 출력되지 않는 것은 `if (i < n)` 때문입니다.

## 4. 과제 — `src/step01_index_task.cu`

`src/step01_index_task.cu`를 새로 작성합니다. 위 예제를 복사해서 고쳐도 됩니다.

1. `n = 1000`, `threadsPerBlock = 256`으로 정하고, 필요한 블록 수를 올림 나눗셈으로 계산해 실행합니다.
2. 커널 `report(int n)`은 다음 경우에만 한 줄씩 출력합니다. 1000개를 모두 출력하면 결과를 읽을 수 없기 때문입니다.
   - 전역 인덱스가 0인 스레드: `gridDim.x`와 `blockDim.x`, 전체 스레드 수
   - 각 블록의 첫 스레드(`threadIdx.x == 0`): 블록 번호와 전역 인덱스
   - 마지막으로 유효한 스레드(`i == n - 1`): 블록 번호, 블록 안 번호, 전역 인덱스
3. 호스트 쪽은 예제처럼 `cudaGetLastError()`와 `cudaDeviceSynchronize()`를 모두 검사합니다.
4. 실행한 뒤, 아래 실험의 결과를 파일 맨 위 주석에 짧게 적습니다.
   - 실험 A: `threadsPerBlock`을 1024로 바꾸면 블록 수와 출력이 어떻게 달라지는가?
   - 실험 B: `threadsPerBlock`을 2048로 바꾸면 무엇이 출력되는가? 그 상태에서 `cudaGetLastError()` 검사만 지우면 어떻게 되는가?
   - 실험 C: `if (i < n)`을 지우면 어떤 전역 인덱스가 추가로 나타나는가?

완료 기준: 기본 설정(256)에서 블록 첫 스레드 4줄, 마지막 유효 스레드 1줄, 그리드 정보 1줄이 출력되고 `done`으로 끝납니다. 실험 A~C의 관찰이 주석으로 남아 있고, `colab sessions`에 남은 세션이 없습니다.

## 5. 확인 질문

답은 주석이나 메모로 적어 두면 다음 리뷰에서 함께 봅니다.

1. 마지막 유효 스레드(`i == 999`)의 `blockIdx.x`와 `threadIdx.x`를 실행하기 전에 손으로 계산해 보세요. 출력과 일치했나요?
2. `cudaDeviceSynchronize()`를 지우면 왜 커널 출력이 보장되지 않나요?
3. 실험 B에서 `cudaDeviceSynchronize()`만으로는 오류를 알아챌 수 없었다면, 그 이유는 무엇이라고 생각하나요? (STEP 04에서 다시 다룹니다.)
4. 다음 단계에서 `if (i < n)` 없이 크기 n인 배열 `a[i]`에 값을 쓴다면 어떤 문제가 생길까요?
