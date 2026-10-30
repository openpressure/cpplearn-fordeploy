#!/usr/bin/env bash
# 사용법: scripts/check.sh <파일.cu>
# 로컬 nvcc로 컴파일만 확인합니다. 이 호스트에는 GPU가 없으므로 실행은 하지 않습니다.
set -euo pipefail

NVCC="${NVCC:-/usr/local/cuda-13.0/bin/nvcc}"
ARCH="${ARCH:-sm_75}"

src="${1:?사용법: scripts/check.sh <파일.cu>}"
name="$(basename "$src" .cu)"
out="/tmp/cudalearn_${name}"

"$NVCC" -arch="$ARCH" -Xcompiler -Wall,-Wextra -o "$out" "$src"
rm -f "$out"
echo "OK: $src"
