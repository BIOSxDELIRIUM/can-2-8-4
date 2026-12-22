#!/bin/bash
# Known answers.  Usage: ./tests.sh [quick]     Works on macOS (clang++) and Linux (g++).  quick (seconds) leaves out the
# two long ones: CA(20;6,4) and the planted arrays.
# Every line checks two things: the number of classes, and the labelled count of the search against the one computed from
# the classes and their groups.  The last test plants known 22-row arrays and looks for them with K=7.
set -u -o pipefail
export LC_ALL=C
cd "$(dirname "$0")" || exit 1
CXX=${CXX:-c++}; if [ -z "${LOW+x}" ]; then LOW=""; command -v taskpolicy >/dev/null && LOW="taskpolicy -b"; fi
TMP=$(mktemp -d "${TMPDIR:-/tmp}/ca284ind.XXXXXX") || exit 1; trap 'rm -f "$TMP"/*; rmdir "$TMP"' EXIT
for p in indep canon plant whole; do $CXX -O3 ${NATIVE--march=native} -std=c++17 -o $p $p.cpp || exit 1; done
bad=0
run() { # V M K  N k v  expected
  local args="$1 $2 $3" nkv="$4 $5 $6" want="$7" t0=$SECONDS got lab1 lab2 verdict=OK
  DUMP=1 $LOW ./indep $args 1 0 | tee >(grep -v '^S ' > "$TMP/info") | $LOW ./canon $nkv > "$TMP/classes" || { echo "FAIL $args: exit $?"; bad=1; return; }
  for i in 1 2 3 4 5 6 7 8 9; do grep -q '^SHARD' "$TMP/info" && break; sleep 0.2; done      # the side pipe may end a moment later
  got=$(awk '/^CLASSES/{print $2}' "$TMP/classes"); lab2=$(awk '/^LABELLED/{print $2}' "$TMP/classes"); lab1=$(awk '/^LABELLED/{print $2}' "$TMP/info")
  [ "$got" = "$want" ] || verdict=FAIL
  [ -n "$lab1" ] && [ "$lab1" = "$lab2" ] || verdict=FAIL
  [ $verdict = OK ] || bad=1
  echo "$verdict CA($4;2,$5,$6) with a symbol of frequency $6: expected $want got $got | labelled: search $lab1 classes $lab2 | $(grep '^SHARD' "$TMP/info") | $(grep -o 'cpu=[0-9.]*' "$TMP/info") wall=$((SECONDS-t0))"
}
second() { # N k v  expected: the other program, all arrays; those with a symbol of frequency v are compared
  local t0=$SECONDS got lab1 lab2 verdict=OK
  DUMP=1 $LOW ./whole $3 $1 $2 1 0 | tee >(grep -v '^S ' > "$TMP/info") | $LOW ./canon $1 $2 $3 - whole > "$TMP/classes" || { echo "FAIL whole $*: exit $?"; bad=1; return; }
  for i in 1 2 3 4 5 6 7 8 9; do grep -q '^SHARD' "$TMP/info" && break; sleep 0.2; done
  got=$(sed -n 's/^CLASSES .*: \([0-9]*\))$/\1/p' "$TMP/classes"); lab2=$(awk '/^LABELLED/{print $2}' "$TMP/classes"); lab1=$(awk '/^LABELLED/{print $2}' "$TMP/info")
  [ "$got" = "$4" ] && [ -n "$lab1" ] && [ "$lab1" = "$lab2" ] || { verdict=FAIL; bad=1; }
  echo "$verdict whole.cpp CA($1;2,$2,$3): with a symbol of frequency $3 expected $4 got $got, all arrays $(awk '/^CLASSES/{print $2}' "$TMP/classes") | labelled: search $lab1 classes $lab2 | $(grep '^SHARD' "$TMP/info") | $(grep -o 'cpu=[0-9.]*' "$TMP/info") wall=$((SECONDS-t0))"
}
planted() { # V N k file
  $LOW ./plant $1 $2 $3 "$4" > "$TMP/dump"; local rc=$? n=0 miss=0 f
  $LOW ./canon $2 $3 $1 "$TMP/found" < "$TMP/dump" > /dev/null || rc=1
  while read -r a; do
    n=$((n+1)); echo "S $a" | ./canon $2 $3 $1 "$TMP/one" > /dev/null || rc=1
    f=$(cut -d' ' -f2 "$TMP/one"); [ -n "$f" ] && grep -q -F "S $f " "$TMP/found" || miss=$((miss+1))
  done < <(grep -v '^#' "$4")
  [ $rc = 0 ] && [ $miss = 0 ] && [ $n -gt 0 ] && echo "OK planted CA($2;2,$3,$1): $n arrays, $(grep '^PLANT units' "$TMP/dump"), classes not met $miss" || { echo "FAIL planted CA($2;2,$3,$1): rc $rc, arrays $n, classes not met $miss"; bad=1; }
}
run 3 8 4   11 5 3   3
run 3 9 5   12 6 3   2
run 3 9 4   12 5 3   766
run 3 10 6  13 7 3   2395
run 4 14 4  18 5 4   201
run 4 15 5  19 6 4   4
run 4 15 6  19 7 4   0
run 4 16 6  20 7 4   0
second 11 5 3   3
second 12 6 3   2
second 12 5 3   766
second 13 7 3   2395
second 18 5 4   201
second 19 6 4   4
second 19 7 4   0
[ "${1:-}" = quick ] || run 4 16 5  20 6 4   25015
[ "${1:-}" = quick ] || planted 4 22 8 planted_22x8.txt
[ $bad = 0 ] && echo "ALL MATCH" || echo "MISMATCH"
exit $bad
