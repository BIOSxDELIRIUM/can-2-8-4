#!/bin/bash
# One-command check of the release.        ./verify_all.sh [quick|tests|shard S|full]
#   quick (default)  check sums, build the programs, check the 22-row array, check the 40 logs of the full run
#                    (214904 units, 0 solutions) and the 20 logs of the reduced run (17481 units, 0 solutions),
#                    with the completeness and double-count checks of collect.py; under a minute.
#   tests            quick, then src/tests.sh quick: published class counts for both search programs.
#   shard S          quick, then recompute shard S (0..39) of the full run with whole.cpp and compare it with its log
#                    (one to three minutes of one core).
#   full             quick, then recompute all 40 shards of the full run into runs/whole_n21k8 and collect them
#                    (about 1.2 core-hours; resumable: run it again and it continues where it stopped).
# Needs bash, a C++17 compiler (clang++ or g++), Python 3.8+.  Prints ALL CHECKS PASSED and exits 0 on success.
set -u -o pipefail
export LC_ALL=C
cd "$(dirname "$0")" || exit 1
ROOT=$PWD; SRC=$ROOT/src; CXX=${CXX:-c++}; PY=${PY:-python3}
fail() { echo "FAILED: $*"; exit 1; }
step() { echo; echo "== $*"; }

step "0. checksums"
if command -v shasum >/dev/null; then SHA="shasum -a 256"; else SHA="sha256sum"; fi
$SHA -c SHA256SUMS > "$ROOT/.sums.out" 2>&1 || { grep -v ': OK$' "$ROOT/.sums.out"; fail "checksum mismatch"; }
echo "$(grep -c ': OK$' "$ROOT/.sums.out") files match SHA256SUMS"; rm -f "$ROOT/.sums.out"

step "1. build ($($CXX --version 2>&1 | head -1); $(uname -sm))"
for p in indep whole canon plant; do
  $CXX -O3 -std=c++17 -o "$SRC/$p" "$SRC/$p.cpp" || fail "cannot build $p"
done
echo "built: indep whole canon plant"

step "2. upper bound: data/upper_22.txt is a CA(22;2,9,4)"
out=$($PY -I "$SRC/check_upper.py" data/upper_22.txt) || fail "upper bound"
echo "$out" | sed -n '1p;$p'
[ "$(echo "$out" | tail -1)" = "OK: CA(22;2,9,4)" ] || fail "upper bound"
$PY -I "$SRC/pairwise.py" selftest || fail "test plans made from the array"

step "3. full run of whole.cpp, N=21 k=8 v=4 (all arrays, uniform or not): the 40 SHARD lines"
L=logs/whole_n21k8
sum=$(for s in $(seq 0 39); do tail -1 "$L/shard_$s.txt"; done | awk '{split($3,a,"="); split($6,b,"="); if ($5 != 214904) bad=1; w+=a[2]; s+=b[2]} END{print NR, w, s, bad+0}')
echo "shards, units, solutions: ${sum% *}   (expected: 40 214904 0)"
[ "$sum" = "40 214904 0 0" ] || fail "full-run logs do not add up"

step "4. collect.py on the full run: every shard present, units add up, classes, double count"
out=$(PROG=whole $PY -I "$SRC/collect.py" 4 21 8 40 "$L") || { echo "$out"; fail "collect.py (whole)"; }
echo "$out"; echo "$out" | grep -q '^CLASSES 0 ' || fail "classes not 0"
rm -f "$L/classes.txt"

step "5. collect.py on the reduced run of indep.cpp (the 17 x 8 problem, 20 shards)"
out=$($PY -I "$SRC/collect.py" 4 17 7 20 logs/reduced_v4m17k7) || { echo "$out"; fail "collect.py (reduced)"; }
echo "$out"; echo "$out" | grep -q 'units 17481 of 17481, solutions 0' || fail "reduced run not complete or not empty"
rm -f logs/reduced_v4m17k7/classes.txt

case "${1:-quick}" in
quick) ;;
tests)
  step "6. known class counts (src/tests.sh quick)"
  out=$(NATIVE= bash "$SRC/tests.sh" quick); echo "$out"
  [ "$(echo "$out" | tail -1)" = "ALL MATCH" ] || fail "tests";;
shard)
  S=${2:?shard number 0..39}
  step "6. recompute shard $S of 40 with whole.cpp and compare with its log"
  T=$(mktemp -d "${TMPDIR:-/tmp}/can284.XXXXXX") || exit 1
  DUMP=1 "$SRC/whole" 4 21 8 40 "$S" > "$T/out" 2> "$T/err" || fail "whole exited with $?"
  new=$(tail -1 "$T/out"); old=$(tail -1 "$L/shard_$S.txt")
  echo "recomputed: $new"; echo "logged:     $old"; grep '^INFO cpu' "$T/out"
  [ "$new" = "$old" ] || fail "shard $S differs from its log"
  [ "$(grep -c '^S ' "$T/out")" = 0 ] || fail "solutions printed"
  rm -rf "$T";;
full)
  step "6. recompute the full run into runs/whole_n21k8 (resumable)"
  NATIVE= PROG=whole bash "$SRC/run.sh" 4 21 8 40 "$ROOT/runs/whole_n21k8" || fail "run.sh"
  PROG=whole $PY -I "$SRC/collect.py" 4 21 8 40 "$ROOT/runs/whole_n21k8" || fail "collect.py on the new run";;
*) sed -n '2,11p' "$0"; exit 2;;
esac
echo; echo "ALL CHECKS PASSED"
