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
