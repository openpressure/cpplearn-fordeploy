/*
실험 결과:

a) D2H cpy를 잊으면 너무나 당연하게도 연산 결과가 호스트로 반환되지 못하고 불일치 개수가 999999개가 나온다. 1개가 빠지는 이유는 i=0인 경우는 통과돼서.(0+0==0, h_c는 0으로 초기화되어 있음)
b) printf("%.1f", d_c[0])은 nvcc 컴파일을 통과한다. 호스트·디바이스 포인터가 둘 다 float*라서 컴파일러가 구분하지 못한다.
   실행하면 호스트가 GPU 메모리 주소를 직접 역참조하므로 Segmentation fault로 종료된다.
c) i<n 검사를 안하는 순간 d_a, d_b, d_c 범위를 초과하는 문제가 발생한다. 범위 밖 스레드는 192개이다.(256-(1000000%256))
   그런데 실행하면 대개 불일치 0, cudaGetLastError와 D2H 복사도 모두 성공으로 나온다. cudaMalloc 할당은 내부 단위로 올림되어서,
   범위 밖 768바이트(192 * 4)가 할당의 여유 공간에 써지기 때문이다. 오류가 안 보일 뿐 정의되지 않은 동작이고, compute-sanitizer 같은 도구로 잡아야 한다.

1. h_c[n-1] = 0.5*999999 + 2.0*999999 = 2.5*999999 = 2499997.5 (float로 정확히 표현되는 값이라 출력과 그대로 비교 가능).
   블록 수는 (1000000+255)/256 = 3907개, 마지막 블록에서 일하지 않는 스레드는 3907*256 - 1000000 = 192개이다.
2. 커널 뒤에 부른 cudaMemcpy는 커널이 끝난 다음에 복사를 시작하고, 복사가 끝날 때까지 호스트를 기다리게 한다(블로킹).
   그래서 CPU가 h_c를 읽는 시점에는 커널과 복사가 모두 끝나 있어서 cudaDeviceSynchronize()가 따로 필요 없다.
3. 포인터 타입이 같아서 컴파일러가 둘을 구분해 주지 못한다. 호스트 포인터를 커널에 넘기거나 디바이스 포인터를 호스트에서 역참조해도(실험 B)
   컴파일은 되고 실행 중에야 터진다. 오류 경로마다 반복한 cudaFree는 RAII로 줄일 수 있다. 생성자에서 cudaMalloc, 소멸자에서 cudaFree를 하는
   클래스로 감싸면 어떤 return 경로로 나가든 자동으로 해제된다.
4. float는 4바이트이므로 H2D는 a, b 두 배열로 8,000,000바이트, D2H는 c 하나로 4,000,000바이트(약 3.81MiB)이다.
   합계 12,000,000바이트를 옮겨서 덧셈 1,000,000번을 하는 셈이라 덧셈 한 번당 12바이트를 옮긴다. 이 과제는 계산보다 데이터 전송 시간이 더 클 가능성이 높다.
*/



#include <cstdio>
#include <vector>

__global__ void vectorAdd(const float* a, const float* b, float* c, int n) {
    int i = static_cast<int>(blockIdx.x * blockDim.x + threadIdx.x);
    if (i < n) {
        c[i] = a[i] + b[i];
    }
}

bool ok(cudaError_t err, const char* what) {
    if (err != cudaSuccess) {
        std::printf("%s 실패: %s\n", what, cudaGetErrorString(err));
        return false;
    }
    return true;
}

int main() {
    constexpr int n = 1000000;
    constexpr size_t bytes = n * sizeof(float);

    // 1) 호스트 메모리: 평소처럼 std::vector를 씁니다.

    std::vector<float> h_a(n);
    std::vector<float> h_b(n);
    std::vector<float> h_c(n);
    for (size_t i = 0; i < h_a.size(); ++i) {
        h_a[i] = 0.5f * static_cast<float>(i);
        h_b[i] = 2.0f * static_cast<float>(i);
    }

    // 2) 디바이스 메모리 할당: d_data에는 GPU 메모리 주소가 담깁니다.
    float* d_a = nullptr;
    if (!ok(cudaMalloc(&d_a, bytes), "cudaMalloc")) {
        return 1;
    }
    float* d_b = nullptr;
    if (!ok(cudaMalloc(&d_b, bytes), "cudaMalloc")) {
        cudaFree(d_a);
        return 1;
    }
    float* d_c = nullptr;
    if (!ok(cudaMalloc(&d_c, bytes), "cudaMalloc")) {
        cudaFree(d_a);
        cudaFree(d_b);
        return 1;
    }

    // 3) 호스트 → 디바이스 복사 (목적지, 원본, 바이트 수, 방향)
    if (!ok(cudaMemcpy(d_a, h_a.data(), bytes, cudaMemcpyHostToDevice), "H2D 복사")) {
        cudaFree(d_a);
        cudaFree(d_b);
        cudaFree(d_c);
        return 1;
    }
    if (!ok(cudaMemcpy(d_b, h_b.data(), bytes, cudaMemcpyHostToDevice), "H2D 복사")) {
        cudaFree(d_a);
        cudaFree(d_b);
        cudaFree(d_c);
        return 1;
    }

    // 4) 커널 실행: 커널에는 디바이스 포인터를 넘깁니다.
    const int threadsPerBlock = 256;
    const int blocks = (n + threadsPerBlock - 1) / threadsPerBlock;
    vectorAdd<<<blocks, threadsPerBlock>>>(d_a, d_b, d_c, n);
    if (!ok(cudaGetLastError(), "커널 실행")) {
        cudaFree(d_a);
        cudaFree(d_b);
        cudaFree(d_c);
        return 1;
    }
    // printf("%.1f", d_c[0]); 실험 B
    // 5) 디바이스 → 호스트 복사: 앞의 커널이 끝난 뒤에 복사가 시작됩니다. / 실험 A
    if (!ok(cudaMemcpy(h_c.data(), d_c, bytes, cudaMemcpyDeviceToHost), "D2H 복사")) {
        cudaFree(d_a);
        cudaFree(d_b);
        cudaFree(d_c);
        return 1;
    }
    
    //결과 출력
    printf("사용된 블록 개수: %d\n", blocks);
    size_t inconsistNum = 0;
    for(size_t i = 0; i < h_c.size(); ++i) {
        if(!(h_a[i] + h_b[i] == h_c[i])) {
            inconsistNum++;
        }
    }
    printf("불일치한 원소 개수: %zu\n", inconsistNum);
    printf("h_c[0]의 값: %.1f\n", h_c[0]);
    printf("h_c[n-1]의 값: %.1f\n", h_c[n-1]);

    // 6) 해제
    cudaFree(d_a);
    cudaFree(d_b);
    cudaFree(d_c);


    return 0;
}
