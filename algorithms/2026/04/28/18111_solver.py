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
class RunResult:
    binary: str
    run_no: int
    elapsed_ms: float
    max_rss_kb: int
    exit_code: int | None
    timed_out: bool
    stdout: bytes
    stderr: bytes


def make_18111_input(n: int, m: int, b: int, seed: int) -> bytes:
    # BOJ 18111 조건:
    # 1 <= N, M <= 500
    # 0 <= B <= 64,000,000
    # 각 칸의 높이: 0 <= height <= 256
    if not (1 <= n <= 500 and 1 <= m <= 500):
        raise ValueError("N, M must satisfy 1 <= N, M <= 500")
    if not (0 <= b <= 64_000_000):
        raise ValueError("B must satisfy 0 <= B <= 64,000,000")

    rng = random.Random(seed)

    lines = [f"{n} {m} {b}\n"]
    for _ in range(n):
        row = [str(rng.randint(0, 256)) for _ in range(m)]
        lines.append(" ".join(row) + "\n")

    return "".join(lines).encode()


def read_input(args: argparse.Namespace) -> bytes:
    if args.input_file:
        return Path(args.input_file).read_bytes()
    return make_18111_input(args.n, args.m, args.b, args.seed)


def wait_with_rusage(pid: int, timeout_sec: float | None):
    start = time.perf_counter()

    while True:
        waited_pid, status, rusage = os.wait4(pid, os.WNOHANG)

        if waited_pid == pid:
            return status, rusage, False

        if timeout_sec is not None and time.perf_counter() - start > timeout_sec:
            try:
                os.kill(pid, 9)
            except ProcessLookupError:
                pass

            waited_pid, status, rusage = os.wait4(pid, 0)
            return status, rusage, True

        time.sleep(0.001)


def status_to_exit_code(status: int) -> int | None:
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
) -> RunResult:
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

        status, rusage, timed_out = wait_with_rusage(proc.pid, timeout_sec)

        end = time.perf_counter()

        stdout_file.seek(0)
        stderr_file.seek(0)

        stdout = stdout_file.read()
        stderr = stderr_file.read()

    return RunResult(
        binary=binary,
        run_no=run_no,
        elapsed_ms=(end - start) * 1000.0,
        max_rss_kb=int(rusage.ru_maxrss),  # Linux: KiB 단위
        exit_code=status_to_exit_code(status),
        timed_out=timed_out,
        stdout=stdout,
        stderr=stderr,
    )


def summarize(results: list[RunResult]) -> None:
    by_bin: dict[str, list[RunResult]] = {}

    for r in results:
        by_bin.setdefault(r.binary, []).append(r)

    print("\n[per-run result]")
    print(
        f"{'binary':<24} {'run':>3} {'time(ms)':>12} "
        f"{'maxRSS(KB)':>12} {'maxRSS(MiB)':>12} {'exit':>6} {'timeout':>8}"
    )
    print("-" * 83)

    for r in results:
        print(
            f"{Path(r.binary).name:<24} "
            f"{r.run_no:>3} "
            f"{r.elapsed_ms:>12.3f} "
            f"{r.max_rss_kb:>12} "
            f"{r.max_rss_kb / 1024:>12.3f} "
            f"{str(r.exit_code):>6} "
            f"{str(r.timed_out):>8}"
        )

    print("\n[summary]")
    print(
        f"{'binary':<24} {'runs':>4} "
        f"{'min(ms)':>12} {'avg(ms)':>12} {'maxRSS(KB)':>12}"
    )
    print("-" * 68)

    for binary, rows in by_bin.items():
        times = [r.elapsed_ms for r in rows]
        mems = [r.max_rss_kb for r in rows]

        print(
            f"{Path(binary).name:<24} "
            f"{len(rows):>4} "
            f"{min(times):>12.3f} "
            f"{statistics.mean(times):>12.3f} "
            f"{max(mems):>12}"
        )


def check_outputs(results: list[RunResult]) -> None:
    if not results:
        return

    base = results[0].stdout.strip()
    mismatches = [r for r in results if r.stdout.strip() != base]

    print("\n[output check]")

    if not mismatches:
        print("All captured outputs are identical.")
        print(f"Output: {base.decode(errors='replace')}")
    else:
        print("Output mismatch detected.")
        for r in results:
            text = r.stdout.decode(errors="replace").strip()
            print(f"- {Path(r.binary).name} run {r.run_no}: {text!r}")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Benchmark compiled C++ binaries for BOJ 18111 with the same valid input."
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
    parser.add_argument("--n", type=int, default=500)
    parser.add_argument("--m", type=int, default=500)
    parser.add_argument("--b", type=int, default=64_000_000)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--repeat", type=int, default=3)
    parser.add_argument(
        "--timeout",
        type=float,
        default=10.0,
        help="seconds per run; use 0 for no timeout",
    )

    args = parser.parse_args()

    if args.repeat < 1:
        raise ValueError("--repeat must be >= 1")

    for binary in args.binaries:
        p = Path(binary)
        if not p.exists():
            raise FileNotFoundError(f"binary not found: {binary}")
        if not os.access(p, os.X_OK):
            raise PermissionError(f"binary is not executable: {binary}")

    input_data = read_input(args)
    timeout_sec = None if args.timeout == 0 else args.timeout

    results: list[RunResult] = []

    for binary in args.binaries:
        for run_no in range(1, args.repeat + 1):
            results.append(run_once(binary, input_data, run_no, timeout_sec))

    summarize(results)
    check_outputs(results)

    bad = [r for r in results if r.exit_code != 0 or r.timed_out]

    if bad:
        print("\n[warning]")
        print("At least one run did not finish normally. Check stderr below.")

        for r in bad:
            err = r.stderr.decode(errors="replace").strip()
            print(
                f"- {Path(r.binary).name} run {r.run_no}: "
                f"exit={r.exit_code}, timeout={r.timed_out}, stderr={err!r}"
            )


if __name__ == "__main__":
    main()