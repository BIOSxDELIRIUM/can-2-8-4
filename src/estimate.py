#!/usr/bin/env python3
"""Cost of a case from random shards, without running it all.   estimate.py V M K SHARDS HOW_MANY [SEED]
Runs HOW_MANY shards chosen at random and prints the mean, the spread and the extrapolation to all SHARDS.
Listing the units is repeated by every shard, so it is measured apart (SAMPLE=0) and counted once per shard."""
import random, re, statistics as st, subprocess, sys
from pathlib import Path
V, M, K, S, n = map(int, sys.argv[1:6]); seed = int(sys.argv[6]) if len(sys.argv) > 6 else 1
exe = str(Path(__file__).resolve().parent / "indep")
def run(s, **env):
    t = subprocess.run([exe, *map(str, (V, M, K, S, s))], stdout=subprocess.PIPE, text=True, check=True, env={"PATH": "/usr/bin:/bin", "LC_ALL": "C", **env}).stdout
    a = re.search(r"^INFO cpu=([\d.]+)", t, re.M); w = re.search(r"^SHARD \d+/\d+ work=(\d+) of (\d+) solutions=(\d+)", t, re.M)
    return float(a[1]), *map(int, w.groups())
listing = run(0, SAMPLE="0")[0]
pick = sorted(random.Random(seed).sample(range(S), n)); rows = [run(s) for s in pick]
cpu = [r[0] - listing for r in rows]; units = sum(r[1] for r in rows); mean = st.mean(cpu); sd = st.stdev(cpu)
err = 2 * sd * (1 - n / S) ** 0.5 / n ** 0.5
print(f"V={V} M={M} K={K}: {rows[0][2]} units, {S} shards; ran {n} at random (seed {seed}): {pick}")
print(f"units done {units} ({100 * units / rows[0][2]:.1f} %), solutions in them {sum(r[3] for r in rows)}")
print(f"listing the units {listing:.2f} s per shard; work per shard mean {mean:.3f} s, sd {sd:.3f}, min {min(cpu):.3f}, max {max(cpu):.3f}")
print(f"all shards: {S * mean:.1f} s of work, 95 % interval about +-{S * err:.1f} s, plus {S * listing:.1f} s of listing = {S * (mean + listing) / 3600:.4f} core-hours")
