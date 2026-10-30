# STEP 03 — Colab 실행 자동화

## 학습 목표와 시작 전 확인

- STEP 01·02에서 손으로 친 명령 중 **매번 반복되는 부분**을 셸 스크립트 하나로 묶습니다.
- `Makefile` 타깃으로 "세션 열기 → 실행 → 세션 닫기"를 짧은 명령으로 부를 수 있게 합니다.
- 원격 명령이 실패했는지를 스크립트가 **스스로 판정**하게 만듭니다. 자동화에서는 실패를 눈으로 찾는 대신 종료 코드로 알려 주어야 합니다.

시작 조건:

- STEP 02의 `src/step02_vector_add.cu`가 불일치 0으로 끝나고, `colab sessions`에 남은 세션이 없어야 합니다.
- 모든 명령은 `cudalearn/` 폴더에서 실행합니다. 스크립트는 `scripts/`, `Makefile`은 `cudalearn/` 바로 아래에 둡니다.

이번 단계는 CUDA 코드를 새로 쓰지 않습니다. STEP 04부터 실험이 늘어나므로, 그 전에 실행 비용(손과 컴퓨트 유닛 모두)을 줄여 두는 단계입니다.

## 1. 핵심 개념

STEP 02에서 파일 하나를 실행하려고 친 명령은 이랬습니다.

```bash
colab upload -s cuda src/step02_vector_add.cu /content/vector_add.cu
echo '!nvcc -arch=sm_75 -o /content/vector_add /content/vector_add.cu && /content/vector_add' \
  | colab exec -s cuda --timeout 120
```

파일마다 달라지는 것은 **이름 하나**(`vector_add`)뿐이고, 나머지는 같습니다. 이 반복을 스크립트로 옮깁니다.

### 셸 스크립트에서 쓸 문법

| 문법 | 의미 |
| --- | --- |
| `#!/usr/bin/env bash` | 첫 줄. 이 파일을 bash로 실행하라는 표시입니다. `chmod +x`로 실행 권한도 줍니다. |
| `set -euo pipefail` | 명령이 실패하면(`-e`) 멈추고, 정의 안 된 변수를 쓰면(`-u`) 오류를 내며, 파이프 중간 명령의 실패도 실패로 봅니다(`pipefail`). |
| `"${1:?메시지}"` | 첫 번째 인자. 없으면 메시지를 출력하고 종료합니다. |
| `"${SESSION:-cuda}"` | 환경 변수 `SESSION`이 있으면 그 값, 없으면 `cuda`. |
| `"$(basename "$src" .cu)"` | `src/step02_vector_add.cu` → `step02_vector_add`. `$(...)`는 명령의 출력을 문자열로 받습니다. |
| `grep -q 패턴 파일` | 패턴이 있으면 종료 코드 0, 없으면 1. 출력은 하지 않습니다. |

변수는 항상 `"$src"`처럼 큰따옴표로 감쌉니다. 경로에 공백이 있어도 한 덩어리로 넘어갑니다.

### Makefile 문법

```make
타깃: 선행조건
	레시피(실행할 명령) ← 줄 앞은 반드시 탭 문자
```

| 문법 | 의미 |
| --- | --- |
| `VAR ?= 값` | 기본값. `make run FILE=src/a.cu`처럼 명령줄에서 덮어쓸 수 있습니다. |
| `$(VAR)` | Make 변수를 펼칩니다. |
| `$$f` | 셸 변수 `$f`. Make가 `$`를 먼저 해석하므로, 셸에 `$`를 넘기려면 두 번 씁니다. |
| `.PHONY: a b` | `a`, `b`는 파일 이름이 아니라 명령 이름이라는 표시. 같은 이름의 파일이 생겨도 항상 실행됩니다. |

레시피의 **각 줄은 서로 다른 셸**에서 실행됩니다. 한 줄에서 `cd`하거나 변수를 만들어도 다음 줄에는 남지 않습니다.

### 원격 명령의 실패를 어떻게 알아내는가

`colab exec`는 원격 **IPython 커널**에 코드를 보냅니다(STEP 01 3절). IPython의 `!명령`은 셸 명령이 실패해도 예외를 내지 않습니다. 따라서 `nvcc`가 컴파일 오류를 내도 셀 실행 자체는 "성공"일 수 있습니다. 그 경우 `colab exec`의 종료 코드만 믿으면 실패를 놓칩니다. `colab exec`가 원격 명령의 실패를 종료 코드로 돌려주는지는 CLI 문서에 나와 있지 않습니다. 이 점은 과제의 실험 A에서 직접 확인합니다.

그래서 성공했을 때만 찍히는 **확인 문자열(sentinel)**을 원격 명령 끝에 붙이고, 로컬에서 그 문자열이 출력에 있는지 검사합니다.

```bash
echo '!nvcc ... && /content/vector_add && echo __CUDALEARN_OK__' | colab exec ...
```

`&&`로 이어 붙였으므로 컴파일이나 실행 중 하나라도 실패하면 `__CUDALEARN_OK__`는 출력되지 않습니다.

## 2. 작은 완성 예제 — 로컬 컴파일 확인

Colab 없이, 이 호스트의 nvcc로 **컴파일만** 확인하는 스크립트와 `Makefile`입니다. 컴퓨트 유닛을 쓰지 않으므로 마음껏 실행해도 됩니다.

`scripts/check.sh`로 저장하고 `chmod +x scripts/check.sh`를 실행합니다.

```bash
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
```

`cudalearn/Makefile`로 저장합니다. 레시피 줄 앞은 **탭**입니다(편집기가 공백으로 바꾸지 않았는지 확인하세요).

```make
SRC ?= src/step02_vector_add.cu

.PHONY: check check-all

# 파일 하나: make check SRC=src/step02_scale_demo.cu
check:
	scripts/check.sh $(SRC)

# src/ 아래 모든 .cu
check-all:
	for f in src/*.cu; do scripts/check.sh "$$f" || exit 1; done
```

```bash
make check
make check SRC=src/step02_scale_demo.cu
make check-all
```

예상 출력(`make check`):

```
scripts/check.sh src/step02_vector_add.cu
OK: src/step02_vector_add.cu
```

- Make는 실행할 레시피를 먼저 한 줄 출력한 뒤 실행합니다. 출력을 숨기려면 레시피 앞에 `@`를 붙입니다.
- `check-all`의 `|| exit 1`이 없으면, 중간 파일이 실패해도 반복문은 끝까지 돌고 마지막 파일의 결과만 종료 코드로 남습니다.
- 레시피에서 명령이 실패하면 Make는 그 자리에서 멈추고 `make: *** [Makefile:..: check] Error 1`을 출력합니다. 종료 코드도 0이 아닙니다.

## 3. 과제 — `scripts/colab_run.sh`와 Colab 타깃

### 3-1. `scripts/colab_run.sh`

`scripts/colab_run.sh <파일.cu>`를 실행하면 아래 일을 하도록 작성합니다. 위 예제의 `check.sh`를 복사해서 고쳐도 됩니다.

1. 세션 이름은 환경 변수 `SESSION`(기본 `cuda`), 아키텍처는 `ARCH`(기본 `sm_75`)에서 받습니다.
2. 파일 이름에서 `name`을 만들고, 파일을 원격 `/content/${name}.cu`로 올립니다.
3. 원격에서 `nvcc -arch=$ARCH`로 `/content/${name}`을 만들고 실행한 뒤, 성공했을 때만 `__CUDALEARN_OK__`를 출력하게 합니다. `--timeout 120`을 붙입니다.
4. `colab exec`의 출력을 화면에 보여 주면서 동시에 임시 파일에도 저장하고, 그 파일에 `__CUDALEARN_OK__`가 없으면 `FAIL: <파일>`을 출력하고 종료 코드 1로 끝냅니다. 있으면 `OK: <파일>`을 출력합니다.

힌트:

- 임시 파일은 `log="$(mktemp)"`로 만들고, 화면과 파일에 동시에 쓰려면 `... | tee "$log"`를 씁니다.
- 원격 명령 문자열 안에 셸 변수를 넣어야 하므로 작은따옴표 대신 큰따옴표로 감쌉니다. 예: `echo "!nvcc -arch=${ARCH} ..."`.
- **주의:** IPython은 `!` 줄 안의 `$이름`을 Python 변수로 바꾸려 합니다. 로컬 bash가 `${ARCH}`를 미리 값으로 바꿔서 보내므로 문제가 없지만, 원격 셸에서 해석될 `$`를 직접 쓰지는 마세요.

### 3-2. `Makefile`에 타깃 추가

예제의 `Makefile`에 아래 변수와 타깃을 추가합니다.

| 타깃 | 하는 일 |
| --- | --- |
| `up` | `colab new -s $(SESSION) --gpu $(GPU)` 후 `colab status -s $(SESSION)` |
| `run` | `SESSION=$(SESSION) ARCH=$(ARCH) scripts/colab_run.sh $(FILE)` |
| `down` | `colab stop -s $(SESSION)` 후 `colab sessions` |
| `sessions` | `colab sessions` |

변수 기본값은 `SESSION ?= cuda`, `GPU ?= T4`, `ARCH ?= sm_75`, `FILE ?= $(SRC)`로 합니다. 새 타깃도 모두 `.PHONY`에 넣습니다.

### 3-3. 실행

```bash
make check-all                             # 올리기 전에 로컬에서 컴파일 오류부터 거릅니다
make up
make run FILE=src/step02_scale_demo.cu
make run FILE=src/step02_vector_add.cu
make down
```

`make up` 이후로는 컴퓨트 유닛이 소모됩니다. 실험까지 모두 마친 뒤 `make down`을 한 번만 실행하되, **중간에 작업을 멈추게 되면 먼저 `make down`부터** 실행하세요.

### 3-4. 실험

결과를 `scripts/colab_run.sh` 맨 위 주석에 짧게 적습니다. 실험마다 고친 부분은 원래대로 되돌립니다.

- 실험 A: `src/` 밖에 일부러 컴파일 오류를 낸 파일(예: `/tmp/broken.cu`, 세미콜론 하나 빼기)을 만듭니다. 확인 문자열 없이 아래 명령을 직접 실행한 뒤 `echo $?`로 `colab exec`의 종료 코드를 확인합니다. 컴파일 오류 메시지는 화면에 나오는가? 종료 코드는 몇인가?
  ```bash
  colab upload -s cuda /tmp/broken.cu /content/broken.cu
  echo '!nvcc -arch=sm_75 -o /content/broken /content/broken.cu' | colab exec -s cuda --timeout 120
  echo $?
  ```
- 실험 B: `make run FILE=/tmp/broken.cu`는 `FAIL`과 함께 0이 아닌 종료 코드로 끝나는가? 스크립트에서 확인 문자열 검사만 지우면 결과가 어떻게 바뀌는가?
- 실험 C: `make down` 이후(세션이 없는 상태)에 `make run`을 실행하면 어느 명령에서, 어떤 메시지로 멈추는가? `FILE` 없이 `scripts/colab_run.sh`만 실행하면 어떻게 되는가?

완료 기준: `make run`으로 `step02_scale_demo`와 `step02_vector_add`가 STEP 02와 같은 결과를 내고 `OK`로 끝납니다. 깨진 파일은 `FAIL`과 종료 코드 1로 끝납니다. 실험 A~C의 관찰이 주석으로 남아 있고, 마지막 `make down`에서 `colab sessions`에 남은 세션이 없습니다.

## 4. 확인 질문

1. 예제의 `check-all`에서 `"$$f"` 대신 `"$f"`라고 쓰면 Make는 이것을 무엇으로 해석하나요? 실제로 어떤 명령이 실행될까요?
2. 실험 A의 결과를 근거로, `set -e`만으로는 왜 원격 컴파일 실패를 잡을 수 없는지(또는 잡을 수 있다면 그래도 확인 문자열을 남겨 둘 이유가 있는지) 설명해 보세요.
3. `run` 타깃이 매번 세션을 새로 만들고 끝나면 닫도록 하지 않고, `up`/`run`/`down`을 나눈 이유는 무엇일까요? 나눠서 생기는 위험은 무엇이고, 이번 단계에서는 그 위험을 어떻게 줄였나요?
4. `cudalearn/` 안에 `check`라는 이름의 파일이 생겼다고 해 봅시다. `.PHONY: check`가 없으면 `make check`는 어떻게 동작할까요?
