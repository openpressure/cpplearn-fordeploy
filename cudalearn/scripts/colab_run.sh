#!/usr/bin/env bash
# 사용법: scripts/colab_run.sh <파일.cu>
# 파일을 Colab 세션에 올려 원격 nvcc로 컴파일·실행하고, 확인 문자열로 성공 여부를 판정합니다.
#
# 실험 결과 (Colab에서 실행한 뒤 기록):
# - 실험 A: (미실행)
# - 실험 B: (미실행)
# - 실험 C: (미실행)
set -euo pipefail

SESSION="${SESSION:-cuda}"
ARCH="${ARCH:-sm_75}"
OK_MARK="__CUDALEARN_OK__"

src="${1:?사용법: scripts/colab_run.sh <파일.cu>}"
name="$(basename "$src" .cu)"
remote="/content/${name}"

colab upload -s "$SESSION" "$src" "${remote}.cu"

log="$(mktemp)"
trap 'rm -f "$log"' EXIT

# colab exec의 종료 코드는 믿지 않고(|| true), 출력에 확인 문자열이 있는지로만 판정합니다.
echo "!nvcc -arch=${ARCH} -o ${remote} ${remote}.cu && ${remote} && echo ${OK_MARK}" \
  | colab exec -s "$SESSION" --timeout 120 | tee "$log" || true

# -x: 줄 전체가 확인 문자열일 때만 맞습니다. 출력에 명령 문자열이 다시 찍혀도 오판하지 않습니다.
if grep -qx "$OK_MARK" "$log"; then
  echo "OK: $src"
else
  echo "FAIL: $src"
  exit 1
fi
