#!/bin/bash
# Resumable run by shards.  Usage: ./run.sh V M K SHARDS OUTDIR [FROM TO]     (shards FROM..TO-1, default all)
# Shard s leaves OUTDIR/shard_<s>.txt (counters; the last line is its SHARD line) and OUTDIR/classes_<s>.txt (one
# representative "S <digits> aut=<n>" of every class of arrays found in it).  A finished shard is never computed again:
# an interrupted run continues where it stopped.  Machines may take disjoint ranges; collect.py needs all files in one place.
# Progress: OUTDIR/progress.log, a line per minute.
# PROG=whole runs whole.cpp instead (then M is the number of rows of the whole array and K the number of its columns).
set -u -o pipefail
cd "$(dirname "$0")" || exit 1
[ $# -ge 5 ] || { sed -n '2,7p' "$0"; exit 2; }
V=$1 M=$2 K=$3 S=$4 OUT=$5 FROM=${6:-0} TO=${7:-$4} PROG=${PROG:-indep}
if [ "$PROG" = whole ]; then N=$M k=$K; else N=$((M+V)) k=$((K+1)); fi
# On macOS shards run at background priority; LOW= (empty) keeps the normal one.
if [ -z "${LOW+x}" ]; then LOW=""; command -v taskpolicy >/dev/null && LOW="taskpolicy -b"; fi
for p in $PROG canon; do      # build if missing, older than the source, or made for another system
  [ -x $p ] && [ ! $p.cpp -nt $p ] && { ./$p > /dev/null 2>&1; [ $? -lt 126 ]; } || ${CXX:-c++} -O3 ${NATIVE--march=native} -std=c++17 -o $p $p.cpp || exit 1
done
mkdir -p "$OUT"
for ((s=FROM; s<TO; s++)); do
  f="$OUT/shard_$s.txt" c="$OUT/classes_$s.txt"
  [ -f "$c" ] && [ -f "$f" ] && tail -1 "$f" | grep -q "^SHARD $s/$S work=" && continue
  DUMP=1 PROGRESS=1 $LOW ./$PROG "$V" "$M" "$K" "$S" "$s" 2>> "$OUT/progress.log" \
    | $LOW ./canon "$N" "$k" "$V" "$c.part" pass > "$f.part" 2>> "$OUT/progress.log" \
    || { echo "$(date '+%F %T') shard $s FAILED" >> "$OUT/progress.log"; exit 1; }
  mv "$c.part" "$c" && mv "$f.part" "$f" || exit 1
  echo "$(date '+%F %T') $(tail -1 "$f") $(grep '^INFO cpu' "$f" | cut -d' ' -f2-3)" >> "$OUT/progress.log"
done
echo "$(date '+%F %T') runner $FROM..$TO finished" >> "$OUT/progress.log"
