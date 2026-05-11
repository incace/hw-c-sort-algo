#!/usr/bin/env python3
import struct
import sys


def read_tape(path: str) -> list[int]:
    with open(path, "rb") as f:
        raw = f.read()
    count = len(raw) // 4
    return list(struct.unpack(f"{count}i", raw[: count * 4]))


def print_tape(label: str, data: list[int]) -> None:
    print(f"\n{'─' * 40}")
    print(f"  {label}  ({len(data)} элементов)")
    print(f"{'─' * 40}")
    for i, v in enumerate(data):
        print(f"  [{i:>4}]  {v}")


def main() -> None:
    if len(sys.argv) == 2:
        data = read_tape(sys.argv[1])
        print_tape(sys.argv[1], data)

    elif len(sys.argv) == 3:
        inp = read_tape(sys.argv[1])
        out = read_tape(sys.argv[2])

        print_tape(f"ВХОД  {sys.argv[1]}", inp)
        print_tape(f"ВЫХОД {sys.argv[2]}", out)

        print(f"\n{'─' * 40}")
        expected = sorted(inp)
        if out == expected:
            print("  ✓ Отсортировано верно")
        else:
            print("  ✗ Ошибка сортировки")
            for i, (a, b) in enumerate(zip(out, expected)):
                if a != b:
                    print(f"    позиция {i}: получено {a}, ожидалось {b}")
        print(f"{'─' * 40}\n")

    else:
        print("Использование:")
        print("  python3 read_tape.py <файл>")
        print("  python3 read_tape.py <вход> <выход>")
        sys.exit(1)


if __name__ == "__main__":
    main()
