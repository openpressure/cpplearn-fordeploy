# CUDA 기초 — C++에서 GPU 프로그래밍으로

C++ 문법(함수, 포인터, 배열, RAII)을 알고 있다는 전제에서, CUDA C++의 기본 실행 모델과 메모리 모델을 단계별로 익힙니다. 각 STEP은 **작은 완성 예제 → 과제 → 확인 질문** 순서로 진행합니다.

## 실행 환경

이 호스트에는 GPU와 `nvcc`가 없습니다. 코드는 여기서 작성하고, 컴파일과 실행은 Google Colab GPU 세션에서 `colab` CLI로 합니다.

| 항목 | 값 (2026-10-25 확인) |
| --- | --- |
| CLI | `~/.local/bin/colab` (google-colab-cli 0.7.5) |
| 기본 GPU | Tesla T4, compute capability 7.5 → `-arch=sm_75` |
| Colab 툴킷 | CUDA 13.0 (`nvcc` V13.0.88), 드라이버 580.82.07 |
| 사용 가능 GPU | T4, L4, G4, A100 (H100 불가) |

- 학습 단계에서는 T4면 충분합니다. 다른 GPU를 쓸 때는 `nvidia-smi --query-gpu=compute_cap --format=csv`로 확인한 값에 맞춰 `-arch`를 바꿉니다(예: L4는 8.9 → `sm_89`).
- **세션은 켜져 있는 동안 컴퓨트 유닛을 소모합니다.** 실습이 끝나면 반드시 `colab stop -s <이름>`을 실행하고, `colab sessions`로 남은 세션이 없는지 확인하세요.

## 로드맵

| STEP | 주제 | 핵심 |
| --- | --- | --- |
| 01 | 첫 커널과 스레드 인덱스 | `__global__`, `<<<blocks, threads>>>`, `blockIdx`/`threadIdx`/`blockDim`, 경계 검사, `cudaDeviceSynchronize`, Colab 수동 실행 |
| 02 | 디바이스 메모리와 벡터 덧셈 | `cudaMalloc`/`cudaMemcpy`/`cudaFree`, 호스트·디바이스 포인터 구분, CPU 결과와 비교 |
| 03 | Colab 실행 자동화 | STEP 01·02에서 손으로 친 명령을 스크립트와 `Makefile` 타깃으로 묶기 |
| 04 | 오류 처리와 RAII | `CUDA_CHECK` 매크로, 실행 오류와 비동기 오류 구분, 디바이스 버퍼 RAII 래퍼 |
| 05 | 그리드-스트라이드 루프와 시간 측정 | 임의 크기 입력 처리, `cudaEvent`로 커널 시간 재기 |
| 06 | 2차원 인덱싱 | `dim3`, 행렬 덧셈, 행 우선 배치와 메모리 병합(coalescing) 입문 |
| 07 | 공유 메모리와 동기화 | `__shared__`, `__syncthreads()`, 타일 행렬 곱 |
| 08 | 리덕션과 원자 연산 | 블록 단위 합계, `atomicAdd`, 경쟁 상태 관찰 |

STEP 02 이후 문서는 앞 단계를 마친 뒤 진행 상황에 맞춰 추가합니다. 위 표는 계획이며 바뀔 수 있습니다.

## 폴더 규칙

- 문서(`STEP_XX.md`)는 `docs/`에, 직접 작성한 `.cu` 파일은 `src/`에 `stepXX_이름.cu` 형식으로 둡니다. 명령은 `cudalearn/` 폴더에서 실행합니다.
- 원격 파일은 Colab 세션의 `/content/` 아래에 둡니다. 세션을 종료하면 원격 파일은 사라지므로, 원본은 항상 `src/`에 있어야 합니다.
