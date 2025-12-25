#!/usr/bin/env python3
import os
import random
import subprocess
import sys
import time

N = 99
M = 9

RNG = random.Random()


def random_row_counts():
    cuts = sorted(RNG.sample(range(1, N), M - 1))
    counts = [cuts[0]]
    counts += [cuts[i] - cuts[i - 1] for i in range(1, M - 1)]
    counts.append(N - cuts[-1])
    return counts


def gen_rows_uniform():
    rows = []
    for c in random_row_counts():
        rows.append([RNG.randint(1, 100) for _ in range(c)])
    return rows


def gen_rows_bimodal():
    rows = []
    for c in random_row_counts():
        row = []
        for _ in range(c):
            if RNG.random() < 0.7:
                row.append(RNG.randint(1, 7))
            else:
                row.append(RNG.randint(60, 100))
        rows.append(row)
    return rows


def gen_rows_clustered():
    base = [RNG.randint(5, 40) for _ in range(RNG.randint(4, 7))]
    rows = []
    for c in random_row_counts():
        rows.append([RNG.choice(base) for _ in range(c)])
    return rows


def gen_rows_near_pairs():
    base = [RNG.randint(10, 80) for _ in range(RNG.randint(5, 8))]
    rows = []
    for c in random_row_counts():
        row = []
        for _ in range(c):
            b = RNG.choice(base)
            if RNG.random() < 0.5:
                row.append(b)
            else:
                row.append(max(1, min(100, b + RNG.choice([-1, 1]))))
        rows.append(row)
    return rows


def gen_rows_same_sum():
    # Build rows with similar sums using a small palette.
    palette = [RNG.randint(6, 20) for _ in range(RNG.randint(5, 7))]
    rows = []
    counts = random_row_counts()
    target = RNG.randint(200, 320)
    for c in counts:
        row = [RNG.choice(palette) for _ in range(c)]
        # Adjust a few entries to get closer to the target.
        delta = target - sum(row)
        for i in range(abs(delta)):
            idx = i % c
            if delta > 0 and row[idx] < 100:
                row[idx] += 1
            elif delta < 0 and row[idx] > 1:
                row[idx] -= 1
        rows.append(row)
    return rows


def rows_to_input(rows, shuffle=True):
    ships = [x for row in rows for x in row]
    if shuffle:
        RNG.shuffle(ships)
    row_sums = [sum(row) for row in rows]
    lines = [f"{N} {M}"]
    lines += [str(x) for x in ships]
    lines += [str(s) for s in row_sums]
    return "\n".join(lines) + "\n"


def rows_to_output(rows):
    out = []
    for row in rows:
        out.append(str(len(row)))
        out.append(" ".join(str(x) for x in row))
    return "\n".join(out) + "\n"


def try_case(rows, silent=True):
    input_text = rows_to_input(rows, shuffle=True)
    proc = subprocess.run(
        ["./solve"],
        input=input_text.encode(),
        stdout=subprocess.DEVNULL if silent else None,
        stderr=subprocess.DEVNULL if silent else None,
    )
    return proc.returncode, input_text


def save_case(rows, prefix):
    os.makedirs("break", exist_ok=True)
    input_path = os.path.join("break", f"{prefix}.in")
    output_path = os.path.join("break", f"{prefix}.out")
    with open(input_path, "w", encoding="utf-8") as f:
        f.write(rows_to_input(rows, shuffle=True))
    with open(output_path, "w", encoding="utf-8") as f:
        f.write(rows_to_output(rows))
    return input_path, output_path


def main():
    strategies = [
        ("uniform", gen_rows_uniform),
        ("bimodal", gen_rows_bimodal),
        ("clustered", gen_rows_clustered),
        ("near_pairs", gen_rows_near_pairs),
        ("same_sum", gen_rows_same_sum),
    ]
    max_attempts = 2000
    start = time.time()
    for attempt in range(1, max_attempts + 1):
        name, gen = random.choice(strategies)
        rows = gen()
        rc, _ = try_case(rows, silent=True)
        if rc == 239:
            prefix = f"fail_{name}_{attempt}"
            in_path, out_path = save_case(rows, prefix)
            elapsed = time.time() - start
            print(f"FOUND {prefix} after {attempt} attempts in {elapsed:.1f}s")
            print(in_path)
            print(out_path)
            return 0
        if attempt % 100 == 0:
            elapsed = time.time() - start
            print(f"tried {attempt}/{max_attempts} in {elapsed:.1f}s", file=sys.stderr)
    print("no failure found")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
