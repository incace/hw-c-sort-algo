#!/usr/bin/env python3
import random
import struct
import subprocess
import sys
import time

N = int(sys.argv[1]) if len(sys.argv) > 1 else 1_000_000
MEM = int(sys.argv[2]) if len(sys.argv) > 2 else 4096

INPUT = "input_test.bin"
OUTPUT = "output_test.bin"
CONFIG = "config_test.cfg"

with open(CONFIG, "w") as f:
    f.write(f"memory_limit_bytes = {MEM}\n")
    f.write("read_delay_ms   = 0\n")
    f.write("write_delay_ms  = 0\n")
    f.write("rewind_delay_ms = 0\n")
    f.write("shift_delay_ms  = 0\n")

print(f"N   = {N:,} элементов  ({N * 4 / 1024 / 1024:.1f} МБ)")
print(f"RAM = {MEM} байт = {MEM // 4} элементов в куче")
print("Генерация...", end=" ", flush=True)

t0 = time.perf_counter()
data = [random.randint(-(2**31), 2**31 - 1) for _ in range(N)]
with open(INPUT, "wb") as f:
    f.write(struct.pack(f"{N}i", *data))
print(f"{time.perf_counter() - t0:.2f}с")

print("Сортировка...", end=" ", flush=True)
t0 = time.perf_counter()
result = subprocess.run(
    ["./build/tape_sort", INPUT, OUTPUT, CONFIG], capture_output=True, text=True
)
elapsed = time.perf_counter() - t0

print(f"{elapsed:.2f}с")
print(result.stdout, end="")

if result.returncode != 0:
    print("ОШИБКА:", result.stderr)
    sys.exit(1)

print("Проверка...", end=" ", flush=True)
t0 = time.perf_counter()
with open(OUTPUT, "rb") as f:
    raw = f.read()
out = list(struct.unpack(f"{len(raw) // 4}i", raw))
ok = out == sorted(data)
print(f"{time.perf_counter() - t0:.2f}с")
print("✓ OK" if ok else "✗ НЕВЕРНО")
