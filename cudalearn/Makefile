SRC ?= src/step02_vector_add.cu
SESSION ?= cuda
GPU ?= T4
ARCH ?= sm_75
FILE ?= $(SRC)

.PHONY: check check-all up run down sessions

# 파일 하나: make check SRC=src/step02_scale_demo.cu
check:
	scripts/check.sh $(SRC)

# src/ 아래 모든 .cu
check-all:
	for f in src/*.cu; do scripts/check.sh "$$f" || exit 1; done

# 세션 열기. 이후로는 컴퓨트 유닛이 소모됩니다.
up:
	colab new -s $(SESSION) --gpu $(GPU)
	colab status -s $(SESSION)

# 파일 하나: make run FILE=src/step02_scale_demo.cu
run:
	SESSION=$(SESSION) ARCH=$(ARCH) scripts/colab_run.sh $(FILE)

# 세션 닫기. 남은 세션이 없는지 함께 확인합니다.
down:
	colab stop -s $(SESSION)
	colab sessions

sessions:
	colab sessions
