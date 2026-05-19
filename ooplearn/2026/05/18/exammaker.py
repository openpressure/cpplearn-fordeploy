import os
import random


CHUNK_SIZE = 1024


def calculate(a, b, op):
    if op == "+":
        return a + b
    if op == "-":
        return a - b
    if op == "*":
        return a * b
    if op == "/":
        return a / b
    return 0


def is_valid_operator(op):
    return op in "+-*/"


def append_file(src_path, fout):
    with open(src_path, "rb") as fin:
        while True:
            data = fin.read(4096)
            if not data:
                break
            fout.buffer.write(data)


def exam_maker(op, num, path):
    answer_path = path + ".answers.tmp"

    try:
        with open(path, "w") as fout, open(answer_path, "w") as answer_out:
            for start in range(0, num, CHUNK_SIZE):
                current_chunk_size = min(CHUNK_SIZE, num - start)
                buffer = [
                    (random.randint(1, 10), random.randint(1, 10))
                    for _ in range(current_chunk_size)
                ]

                for i, (a, b) in enumerate(buffer):
                    fout.write(f"{start + i + 1}. {a} {op} {b} = ?\n")

                for i, (a, b) in enumerate(buffer):
                    answer_out.write(
                        f"{num + start + i + 1}. {a} {op} {b} = "
                        f"{calculate(a, b, op)}\n"
                    )

                fout.flush()
                answer_out.flush()

        with open(path, "a") as fout:
            append_file(answer_path, fout)
    finally:
        if os.path.exists(answer_path):
            os.remove(answer_path)

    return 0


def main():
    path = input("File save PATH(Default: ./exam.txt): ")
    op = input("Operator(+-*/): ")
    if not is_valid_operator(op):
        return 1

    num = int(input("Problem number: "))
    if num < 1:
        return 1

    return exam_maker(op, num, path)


if __name__ == "__main__":
    raise SystemExit(main())
