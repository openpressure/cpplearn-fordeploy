#!/usr/bin/env python3
import argparse
import os
import random
import statistics
import subprocess
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path


@dataclass
class MemorySample:
    rss_kb: int = 0
    pss_kb: int = 0
    private_kb: int = 0


@dataclass
class RunResult:
    binary: str
    run_no: int
    elapsed_ms: float
    ru_maxrss_kb: int
    peak_rss_kb: int
    peak_pss_kb: int
    peak_private_kb: int
    exit_code: int | None
    timed_out: bool
    stdout: bytes
    stderr: bytes


def make_18111_input(n: int, m: int, b: int, seed: int) -> bytes:
    """
    BOJ 18111 조건에 맞는 입력을 생성합니다.

    조건:
    - 1 <= N, M <= 500
    - 0 <= B <= 64,000,000
    - 0 <= height <= 256
    """
    if not (1 <= n <= 500 and 1 <= m <= 500):
        raise ValueError("N and M must satisfy 1 <= N, M <= 500")

    if not (0 <= b <= 64_000_000):
        raise ValueError("B must satisfy 0 <= B <= 64,000,000")

    rng = random.Random(seed)

    lines = [f"{n} {m} {b}\n"]

    for _ in range(n):
        row = [str(rng.randint(0, 256)) for _ in range(m)]
        lines.append(" ".join(row) + "\n")

    return "".join(lines).encode()


def read_input(args: argparse.Namespace) -> bytes:
    """
    사용자가 --input-file을 주면 해당 파일을 사용하고,
    그렇지 않으면 BOJ 18111 조건에 맞는 입력을 자동 생성합니다.
    """
    if args.input_file:
        return Path(args.input_file).read_bytes()

    return make_18111_input(
        n=args.n,
        m=args.m,
        b=args.b,
        seed=args.seed,
    )


def read_smaps_rollup(pid: int) -> MemorySample | None:
    """
    Linux /proc/<pid>/smaps_rollup 기반 메모리 샘플링.

    반환값:
    - rss_kb: Rss
    - pss_kb: Pss
    - private_kb: Private_Clean + Private_Dirty

    주의:
    대상 프로세스가 매우 빨리 종료되면 파일을 읽는 도중 /proc/<pid>가 사라질 수 있습니다.
    이 경우 OSError가 발생할 수 있으므로 None을 반환합니다.
    """
    path = f"/proc/{pid}/smaps_rollup"

    rss = 0
    pss = 0
    private_clean = 0
    private_dirty = 0

    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                parts = line.split()

                if len(parts) < 2:
                    continue

                key = parts[0].rstrip(":")

                try:
                    value = int(parts[1])
                except ValueError:
                    continue

                if key == "Rss":
                    rss = value
                elif key == "Pss":
                    pss = value
                elif key == "Private_Clean":
                    private_clean = value
                elif key == "Private_Dirty":
                    private_dirty = value

        return MemorySample(
            rss_kb=rss,
            pss_kb=pss,
            private_kb=private_clean + private_dirty,
        )

    except OSError:
        return None


def read_status_vmrss(pid: int) -> MemorySample | None:
    """
    smaps_rollup을 읽지 못할 때 사용하는 fallback입니다.

    /proc/<pid>/status의 VmRSS만 읽습니다.
    이 경우 PSS와 Private 메모리는 얻을 수 없습니다.
    """
    path = f"/proc/{pid}/status"

    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            for line in f:
                if line.startswith("VmRSS:"):
                    parts = line.split()
                    return MemorySample(rss_kb=int(parts[1]))

    except OSError:
        return None

    return None


def read_memory_sample(pid: int) -> MemorySample | None:
    """
    우선 smaps_rollup을 사용하고,
    실패하면 /proc/<pid>/status의 VmRSS를 사용합니다.
    """
    sample = read_smaps_rollup(pid)

    if sample is not None:
        return sample

    return read_status_vmrss(pid)


def status_to_exit_code(status: int) -> int | None:
    """
    wait4()가 반환한 status 값을 일반적인 exit code 형태로 변환합니다.

    정상 종료:
    - 프로그램이 return 0이면 0
    - 프로그램이 return 1이면 1

    시그널 종료:
    - SIGKILL로 종료되면 -9
    - SIGSEGV로 종료되면 -11
    """
    if os.WIFEXITED(status):
        return os.WEXITSTATUS(status)

    if os.WIFSIGNALED(status):
        return -os.WTERMSIG(status)

    return None


def run_once(
    binary: str,
    input_data: bytes,
    run_no: int,
    timeout_sec: float | None,
    sample_interval_sec: float,
) -> RunResult:
    """
    하나의 바이너리를 한 번 실행하고 시간/메모리/출력을 측정합니다.
    """
    binary_path = str(Path(binary).resolve())

    with tempfile.TemporaryFile() as stdin_file, \
         tempfile.TemporaryFile() as stdout_file, \
         tempfile.TemporaryFile() as stderr_file:

        stdin_file.write(input_data)
        stdin_file.seek(0)

        start = time.perf_counter()

        proc = subprocess.Popen(
            [binary_path],
            stdin=stdin_file,
            stdout=stdout_file,
            stderr=stderr_file,
        )

        pid = proc.pid

        peak_rss_kb = 0
        peak_pss_kb = 0
        peak_private_kb = 0

        timed_out = False
        status = None
        rusage = None

        while True:
            sample = read_memory_sample(pid)

            if sample is not None:
                peak_rss_kb = max(peak_rss_kb, sample.rss_kb)
                peak_pss_kb = max(peak_pss_kb, sample.pss_kb)
                peak_private_kb = max(peak_private_kb, sample.private_kb)

            waited_pid, status_candidate, rusage_candidate = os.wait4(
                pid,
                os.WNOHANG,
            )

            if waited_pid == pid:
                status = status_candidate
                rusage = rusage_candidate
                break

            if timeout_sec is not None and time.perf_counter() - start > timeout_sec:
                timed_out = True

                try:
                    os.kill(pid, 9)
                except ProcessLookupError:
                    pass

                waited_pid, status_candidate, rusage_candidate = os.wait4(pid, 0)

                status = status_candidate
                rusage = rusage_candidate
                break

            time.sleep(sample_interval_sec)

        # 프로세스가 너무 빨리 끝나서 /proc 샘플을 거의 못 잡은 경우를 대비한 fallback입니다.
        # ru_maxrss는 Linux에서 KiB 단위입니다.
        if rusage is not None:
            peak_rss_kb = max(peak_rss_kb, int(rusage.ru_maxrss))

        end = time.perf_counter()

        stdout_file.seek(0)
        stderr_file.seek(0)

        stdout = stdout_file.read()
        stderr = stderr_file.read()

    return RunResult(
        binary=binary,
        run_no=run_no,
        elapsed_ms=(end - start) * 1000.0,
        ru_maxrss_kb=int(rusage.ru_maxrss) if rusage is not None else 0,
        peak_rss_kb=peak_rss_kb,
        peak_pss_kb=peak_pss_kb,
        peak_private_kb=peak_private_kb,
        exit_code=status_to_exit_code(status) if status is not None else None,
        timed_out=timed_out,
        stdout=stdout,
        stderr=stderr,
    )


def summarize(results: list[RunResult]) -> None:
    """
    개별 실행 결과와 바이너리별 요약 결과를 출력합니다.
    """
    print("\n[per-run result]")
    print(
        f"{'binary':<24} "
        f"{'run':>3} "
        f"{'time(ms)':>12} "
        f"{'ruRSS(KB)':>10} "
        f"{'peakRSS':>10} "
        f"{'peakPSS':>10} "
        f"{'private':>10} "
        f"{'exit':>6} "
        f"{'timeout':>8}"
    )
    print("-" * 105)

    for r in results:
        print(
            f"{Path(r.binary).name:<24} "
            f"{r.run_no:>3} "
            f"{r.elapsed_ms:>12.3f} "
            f"{r.ru_maxrss_kb:>10} "
            f"{r.peak_rss_kb:>10} "
            f"{r.peak_pss_kb:>10} "
            f"{r.peak_private_kb:>10} "
            f"{str(r.exit_code):>6} "
            f"{str(r.timed_out):>8}"
        )

    print("\n[summary]")
    print(
        f"{'binary':<24} "
        f"{'runs':>4} "
        f"{'min(ms)':>12} "
        f"{'avg(ms)':>12} "
        f"{'max ruRSS':>10} "
        f"{'max PSS':>10} "
        f"{'max private':>12}"
    )
    print("-" * 92)

    grouped: dict[str, list[RunResult]] = {}

    for r in results:
        grouped.setdefault(r.binary, []).append(r)

    for binary, rows in grouped.items():
        times = [r.elapsed_ms for r in rows]

        print(
            f"{Path(binary).name:<24} "
            f"{len(rows):>4} "
            f"{min(times):>12.3f} "
            f"{statistics.mean(times):>12.3f} "
            f"{max(r.ru_maxrss_kb for r in rows):>10} "
            f"{max(r.peak_pss_kb for r in rows):>10} "
            f"{max(r.peak_private_kb for r in rows):>12}"
        )


def check_outputs(results: list[RunResult]) -> None:
    """
    모든 실행 결과의 stdout이 같은지 확인합니다.
    같은 문제에 대한 두 풀이를 비교하는 경우 출력이 반드시 같아야 합니다.
    """
    if not results:
        return

    base = results[0].stdout.strip()

    print("\n[output check]")

    if all(r.stdout.strip() == base for r in results):
        print("All captured outputs are identical.")
        print(f"Output: {base.decode(errors='replace')}")
    else:
        print("Output mismatch detected.")

        for r in results:
            output = r.stdout.decode(errors="replace").strip()
            print(f"- {Path(r.binary).name} run {r.run_no}: {output!r}")


def print_bad_runs(results: list[RunResult]) -> None:
    """
    비정상 종료, timeout이 발생한 실행이 있으면 stderr를 출력합니다.
    """
    bad = [r for r in results if r.exit_code != 0 or r.timed_out]

    if not bad:
        return

    print("\n[warning]")
    print("At least one run did not finish normally.")

    for r in bad:
        stderr = r.stderr.decode(errors="replace").strip()

        print(
            f"- {Path(r.binary).name} run {r.run_no}: "
            f"exit={r.exit_code}, timeout={r.timed_out}, stderr={stderr!r}"
        )


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Benchmark compiled C++ binaries for BOJ 18111 "
            "using the same valid input and Linux /proc memory sampling."
        )
    )

    parser.add_argument(
        "binaries",
        nargs="+",
        help="compiled executable paths, e.g. ./sol1 ./sol2",
    )

    parser.add_argument(
        "--input-file",
        help="use an existing BOJ 18111 input file instead of generating one",
    )

    parser.add_argument(
        "--n",
        type=int,
        default=500,
        help="N value for generated input. Default: 500",
    )

    parser.add_argument(
        "--m",
        type=int,
        default=500,
        help="M value for generated input. Default: 500",
    )

    parser.add_argument(
        "--b",
        type=int,
        default=64_000_000,
        help="B value for generated input. Default: 64,000,000",
    )

    parser.add_argument(
        "--seed",
        type=int,
        default=42,
        help="random seed for generated input. Default: 42",
    )

    parser.add_argument(
        "--repeat",
        type=int,
        default=5,
        help="number of repeated runs per binary. Default: 5",
    )

    parser.add_argument(
        "--timeout",
        type=float,
        default=10.0,
        help="seconds per run. Use 0 for no timeout. Default: 10.0",
    )

    parser.add_argument(
        "--sample-interval-ms",
        type=float,
        default=0.5,
        help="memory sampling interval in milliseconds. Default: 0.5",
    )

    return parser.parse_args()


def validate_args(args: argparse.Namespace) -> None:
    if args.repeat < 1:
        raise ValueError("--repeat must be >= 1")

    if args.sample_interval_ms <= 0:
        raise ValueError("--sample-interval-ms must be positive")

    if args.input_file is None:
        if not (1 <= args.n <= 500 and 1 <= args.m <= 500):
            raise ValueError("--n and --m must satisfy 1 <= N, M <= 500")

        if not (0 <= args.b <= 64_000_000):
            raise ValueError("--b must satisfy 0 <= B <= 64,000,000")

    for binary in args.binaries:
        path = Path(binary)

        if not path.exists():
            raise FileNotFoundError(f"binary not found: {binary}")

        if not os.access(path, os.X_OK):
            raise PermissionError(f"binary is not executable: {binary}")


def main() -> None:
    args = parse_args()
    validate_args(args)

    input_data = read_input(args)

    timeout_sec = None if args.timeout == 0 else args.timeout
    sample_interval_sec = args.sample_interval_ms / 1000.0

    results: list[RunResult] = []

    for binary in args.binaries:
        for run_no in range(1, args.repeat + 1):
            result = run_once(
                binary=binary,
                input_data=input_data,
                run_no=run_no,
                timeout_sec=timeout_sec,
                sample_interval_sec=sample_interval_sec,
            )

            results.append(result)

    summarize(results)
    check_outputs(results)
    print_bad_runs(results)


if __name__ == "__main__":
    main()