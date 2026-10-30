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
