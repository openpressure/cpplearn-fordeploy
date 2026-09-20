#!/usr/bin/env python3
"""현재 test.cpp를 수정하지 않고 STEP 04 공개 인터페이스를 검사합니다."""

import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--skip-leaks", action="store_true",
                        help="ptrace 제약 시에만 사용: 누수 검사는 수행하지 않음")
    args = parser.parse_args()
    if args.skip_leaks and not args.sanitize:
        parser.error("--skip-leaks requires --sanitize")

    folder = Path(__file__).resolve().parent
    source = (folder.parent / "test.cpp").read_text()
    # 단일 학습 파일의 클래스와 실험 함수는 재사용하고 기존 main만 제외합니다.
    # 일반 C++ 파서가 아니므로 파일 구조가 바뀌면 이 경계를 조정해야 합니다.
    matches = list(re.finditer(r"^int\s+main\s*\(\s*\)\s*\{", source, re.MULTILINE))
    if len(matches) != 1:
        parser.error("test.cpp에 독립된 int main() 정의 하나가 필요합니다")

    with tempfile.TemporaryDirectory(prefix="cppl_step04_") as directory:
        temporary = Path(directory)
        (temporary / "learner_under_test.hpp").write_text(source[:matches[0].start()])
        binary = temporary / "step04_tests"
        command = ["g++", "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-Wshadow",
                   "-I", str(temporary), str(folder / "step04_tests.cpp"), "-o", str(binary)]
        if args.sanitize:
            command += ["-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        compiled = subprocess.run(command, check=False)
        if compiled.returncode:
            return compiled.returncode
        environment = os.environ.copy()
        if args.sanitize:
            environment["ASAN_OPTIONS"] = "detect_leaks=" + ("0" if args.skip_leaks else "1")
            environment["UBSAN_OPTIONS"] = "halt_on_error=1:print_stacktrace=1"
        # 생성·소멸 로그는 숨기고, 테스트 결과와 sanitizer 진단은 stderr에 남깁니다.
        result = subprocess.run([str(binary)], env=environment,
                                stdout=subprocess.DEVNULL, check=False)
        return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
