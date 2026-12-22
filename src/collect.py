#!/usr/bin/env python3
"""Checks that a sharded run is complete and counts its classes.   collect.py V M K SHARDS OUTDIR
Fails unless every shard is present and belongs to this case, all shards agree on the number of units, the units add up to
it, and the number of labelled solutions counted by the search equals the number computed from the classes and their
automorphism groups.  Writes OUTDIR/classes.txt, one representative per class.  PROG=whole: the run was made by whole.cpp."""
import os, re, subprocess, sys
from pathlib import Path
V, M, K, S = map(int, sys.argv[1:5]); out = Path(sys.argv[5]); here = Path(__file__).resolve().parent
whole = os.environ.get("PROG") == "whole"; N, k = (M, K) if whole else (M + V, K + 1)
work = sols = lab = 0; cpu = 0.0; totals = set(); missing = []; forms = set()
for s in range(S):
    f, c = out / f"shard_{s}.txt", out / f"classes_{s}.txt"
    text = f.read_text() if f.exists() and c.exists() else ""
    m = re.fullmatch(rf"SHARD {s}/{S} work=(\d+) of (\d+) solutions=(\d+)", text.rstrip("\n").rsplit("\n", 1)[-1])
    if not m: missing.append(s); continue
    i = re.search(r"^INFO V=(\d+) M=(\d+) K=(\d+) ", text, re.M)
    if tuple(map(int, i.groups())) != (V, M, K): sys.exit(f"shard {s} belongs to another case")
    mine = [line.split()[1] for line in c.read_text().splitlines() if line.startswith("S ")]
    n, read = map(int, re.search(r"^IN THIS SHARD CLASSES (\d+)  \(arrays read (\d+),", text, re.M).groups())
    if read != int(m[3]) or n != len(mine): sys.exit(f"shard {s}: arrays printed, arrays read and classes written do not match")
    forms.update(mine)
    work += int(m[1]); totals.add(int(m[2])); sols += int(m[3])
    lab += int(re.search(r"^LABELLED (\d+)", text, re.M)[1]); cpu += float(re.search(r"^INFO cpu=([\d.]+)", text, re.M)[1])
if missing: sys.exit(f"INCOMPLETE: {len(missing)} of {S} shards missing, first {missing[:10]}")
if len(totals) != 1 or work not in totals: sys.exit(f"UNITS DO NOT ADD UP: {work} of {totals}")
p = subprocess.run([str(here / "canon"), str(N), str(k), str(V), str(out / "classes.txt")] + ["whole"] * whole,
                   input="".join(f"S {x}\n" for x in sorted(forms)), stdout=subprocess.PIPE, text=True)
if p.returncode: sys.exit("canon failed")
rep = p.stdout
print(f"CA({N};2,{k},{V}){'' if whole else f' with a symbol of frequency {V}'}: shards {S}, units {work} of {totals.pop()}, solutions {sols}, search cpu {cpu:.1f} s\n{rep}LABELLED by search {lab}")
if int(re.search(r"^CLASSES (\d+)", rep, re.M)[1]) != len(forms): sys.exit("REPRESENTATIVES ARE NOT CANONICAL")
same = lab == int(re.search(r"^LABELLED (\d+)", rep, re.M)[1])
print("DOUBLE COUNT OK" if same else "DOUBLE COUNT MISMATCH"); sys.exit(not same)
