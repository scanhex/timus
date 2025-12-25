#!/usr/bin/env python3
import random
from itertools import combinations

random.seed(1)

# ---- Base adversarial gadgets (sum(ships)==sum(rows)) ----
A_ships = [11, 10, 4, 8, 11, 9, 5, 12, 10, 5]
A_rows  = [10, 25, 25, 25]

Aeq_ships = A_ships + [15]
Aeq_rows  = [25, 25, 25, 25]

B_ships = [9, 10, 8, 13, 15, 7, 13, 9, 12, 10]
B_rows  = [33, 33, 33, 7]

Beq_ships = B_ships + [13, 13]
Beq_rows  = [33, 33, 33, 33]

GADGETS = {
    "A":   (A_ships,   A_rows),
    "Aeq": (Aeq_ships, Aeq_rows),
    "B":   (B_ships,   B_rows),
    "Beq": (Beq_ships, Beq_rows),
}

PRIMES = [97, 89, 83, 79, 73, 71, 67, 61, 59, 53]

def scale(lst, k):
    return [x * k for x in lst]

def subset_sums_bitset(vals):
    S = sum(vals)
    bs = 1  # bit i means sum i achievable
    for v in vals:
        bs |= (bs << v)
    return bs, S

def can_make_sum(bs, t):
    if t < 0: return False
    return ((bs >> t) & 1) != 0

def pick_prime(gadget_ships, gadget_rows, filler_count):
    # Choose p so that:
    # 1) p cannot "leak" into any gadget row: for each L, no subset sums to (L - k*p) for k>=1.
    # 2) gadget ships cannot leak into filler row: no non-empty subset sum is multiple of p.
    bs, S = subset_sums_bitset(gadget_ships)

    for p in PRIMES:
        if p > 100:
            continue

        # (1) prevent p in gadget rows (k is usually only 1 since p is big)
        ok = True
        for L in gadget_rows:
            for k in range(1, L // p + 1):
                rem = L - k * p
                if can_make_sum(bs, rem):
                    ok = False
                    break
            if not ok:
                break
        if not ok:
            continue

        # (2) prevent gadget ships contributing to filler row (multiple-of-p subset sums)
        # any positive subset sum that is divisible by p would allow mixing into filler row.
        for m in range(p, S + 1, p):
            if can_make_sum(bs, m):
                ok = False
                break
        if not ok:
            continue

        # Also ensure p itself doesn't appear among gadget ships (not necessary but nice)
        if p in gadget_ships:
            continue

        return p

    raise RuntimeError("No suitable prime found; tweak PRIMES or scales.")

def emit_case(g1_name, s1, g2_name, s2):
    g1_ships0, g1_rows0 = GADGETS[g1_name]
    g2_ships0, g2_rows0 = GADGETS[g2_name]

    g1_ships = scale(g1_ships0, s1)
    g1_rows  = scale(g1_rows0,  s1)

    g2_ships = scale(g2_ships0, s2)
    g2_rows  = scale(g2_rows0,  s2)

    gadget_ships = g1_ships + g2_ships
    gadget_rows  = g1_rows + g2_rows

    # Force N=99, M=9: two 4-row gadgets + 1 filler row
    assert len(gadget_rows) == 8
    filler_count = 99 - len(gadget_ships)
    assert filler_count > 0

    p = pick_prime(gadget_ships, gadget_rows, filler_count)

    filler_ships = [p] * filler_count
    filler_row = [p * filler_count]

    ships = gadget_ships + filler_ships
    rows = g1_rows + g2_rows + filler_row

    assert len(ships) == 99
    assert len(rows) == 9
    assert all(1 <= x <= 100 for x in ships)

    # shuffle ship order (rows must stay in input order)
    random.shuffle(ships)

    print(len(ships), len(rows))
    for x in ships:
        print(x)
    for x in rows:
        print(x)

# ---- Build several max cases ----
# These pairs are chosen so gadget ship sets are "mod-separated" enough to behave independently.
CONFIGS = [
    ("A",   4, "B",   3),
    ("A",   2, "B",   3),
    ("Aeq", 4, "B",   3),
    ("A",   4, "Beq", 3),
    ("Aeq", 4, "Beq", 3),
]

for i, cfg in enumerate(CONFIGS):
    emit_case(*cfg)
    if i + 1 != len(CONFIGS):
        print()

