#!/usr/bin/env python3
"""Checks a covering array of strength 2.   check_upper.py FILE [V]        (V = 4 by default)
Rows are the lines made of digits; empty lines and lines starting with # are skipped.  Uses nothing from the search programs.
Every pair of columns must show all V*V ordered pairs; the report gives the number of pairs checked and the thinnest coverage."""
import re, sys
from collections import Counter
from itertools import combinations, product

path = sys.argv[1]; V = int(sys.argv[2]) if len(sys.argv) > 2 else 4
rows = [line.split() and line.strip() for line in open(path, encoding="utf-8")]
rows = [r for r in rows if r and not r.startswith("#")]
if not rows or any(not re.fullmatch(r"[0-9]+", r) for r in rows): sys.exit("BAD FILE: a row is not made of digits")
k = len(rows[0])
if any(len(r) != k for r in rows) or any(int(x) >= V for r in rows for x in r): sys.exit("BAD FILE: row length or symbol")
missing, least = [], 10 ** 9
for a, b in combinations(range(k), 2):
    seen = Counter((r[a], r[b]) for r in rows)
    for x, y in product(map(str, range(V)), repeat=2):
        if not seen[x, y]: missing.append((a, b, x, y))
        least = min(least, seen[x, y])
print(f"array {len(rows)} x {k} over {V} symbols: {k * (k - 1) // 2} column pairs, {k * (k - 1) // 2 * V * V} pairs to cover, uncovered {len(missing)}, least multiplicity {least}")
for c in range(k): print(f"  column {c}: " + " ".join(f"{x}x{n}" for x, n in sorted(Counter(r[c] for r in rows).items())))
if missing: print("UNCOVERED", missing[:10]); sys.exit(1)
print(f"OK: CA({len(rows)};2,{k},{V})")
