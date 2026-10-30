/*

실험 결과:
기본: 블록 수가 4개로 쪼개지고, 출력이 1000번 반복이 아니라 report() 함수에 따라 INIT 한번, BLOCK_START 네번, LAST 한번으로 총 6번 호출된다.
A: 블록 수가 1개로 줄어든다((1000 + 1023) / 1024 = 1). INIT 1, BLOCK_START 1, LAST 1로 총 3줄이 출력되고, LAST는 블록 0, 블록 내 번호 999, 전역 999이다.
B: 아예 실행이 되지 않는다(launch error: Invalid argument), 에러 검사를 끄면 코드가 동작은 하나, 응답을 아예 뱉지 못한다.
C: 기본 실험에서와 결과가 차이가 없다.(report() 자체가 1001~1024 전역 인덱스를 가진 스레드에게 시키는 게 없다.)

확인 질문:
1. 손 계산: blockIdx.x = 999 / 256 = 3, threadIdx.x = 999 - 3 * 256 = 231. 출력(블록 3, 스레드 231, 전역 999)과 일치했다.
2. sync를 안 기다려주면 GPU job이 끝나기도 전에 호스트의 메인 루프가 종료되어버리는 불상사가 일어난다.
3. 2048은 블록당 최대 스레드 수(1024)를 넘는 실행 설정 오류라서 커널이 아예 시작되지 않는다. 이 오류는 <<<>>> 호출 시점에 정해져 "마지막 오류" 상태에만 기록되므로 cudaGetLastError()로 꺼내야 한다.
   cudaDeviceSynchronize()는 이미 시작된 GPU 작업을 기다리고 그 실행 중에 난 오류(비동기 오류)를 돌려주는데, 시작된 작업이 없으니 cudaSuccess를 돌려준다. 그래서 검사를 지우면 커널 출력 없이 done만 나온다.
4. n을 초과하는 값(threads*blocks에서 n 값을 초과하는 자투리 스레드들)에서의 스레드들까지 연산을 시도하고, 그 값을 배열이 감당 가능한 이상의 인덱스에 쓰려 시도함으로서 오류가 발생한다.
*/

#include <iostream>
#include <algorithm>
#include <cstdio>

// __global__: CPU(호스트)가 호출하고 GPU(디바이스)에서 실행되는 함수, 즉 커널입니다.
__global__ void hello(int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;  // 전체 그리드에서 이 스레드의 번호
    if (i < n) {
        printf("block %d, thread %d -> global %d\n", blockIdx.x, threadIdx.x, i);
    }
}

__global__ void report(int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (i==0) {
        printf("[INIT]현재 이 그리드에서 실행 중인 블록의 개수: %d\n현재 이 블록에서 실행중인 스레드 수: %d \n현재 총 스레드 개수: %d\n", gridDim.x, blockDim.x, blockDim.x*gridDim.x);
    }
    if (threadIdx.x ==0) {
        printf("[BLOCK_START]현재 블록 번호: %d\n현재 전역 인덱스: %d\n", blockIdx.x, i);
    }
    if (i == n - 1) {
        printf("[LAST]이 그리드의 마지막 스레드입니다. 블록 번호: %d\n블록 내 스레드 번호: %d\n전역 인덱스 번호: %d\n", blockIdx.x, threadIdx.x, i);
    }
    

}

int main() {
    const int n = 1000;
    const int threadsPerBlock = 256;
    const int blocks = (n + threadsPerBlock - 1) / threadsPerBlock;  // 올림 나눗셈: 3

    std::printf("launch: %d blocks x %d threads = %d threads (n = %d)\n",
                blocks, threadsPerBlock, blocks * threadsPerBlock, n);
    report<<<blocks, threadsPerBlock>>>(n);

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
