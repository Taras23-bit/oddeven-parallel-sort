#!/usr/bin/env bash
# Вимірювання прискорення (speedup) та ефективності паралельного Odd-Even Sort.
# Запускає сортування для різної кількості процесів і розмірів масиву,
# збирає результати у results.csv і друкує таблицю speedup/efficiency.
set -euo pipefail

cd "$(dirname "$0")/.."

SIZE="${SIZE:-2000000}"
PROCS="${PROCS:-1 2 4 8}"
SEED="${SEED:-42}"
OUT="${OUT:-results.csv}"
MPIRUN_FLAGS="${MPIRUN_FLAGS:---oversubscribe}"

echo "p,n,seconds" > "$OUT"
for p in $PROCS; do
    echo ">> p=$p, n=$SIZE ..." >&2
    line=$(mpirun $MPIRUN_FLAGS -np "$p" python src/oddeven_sort.py \
        --size "$SIZE" --seed "$SEED" --csv)
    echo "$line" >> "$OUT"
done

echo "" >&2
python - "$OUT" <<'PY'
import csv, sys
rows = list(csv.DictReader(open(sys.argv[1])))
t1 = next(float(r["seconds"]) for r in rows if r["p"] == "1")
print(f"{'p':>3} {'n':>10} {'T(p), c':>12} {'Speedup':>9} {'Eff.':>7}")
print("-" * 46)
for r in rows:
    p = int(r["p"]); t = float(r["seconds"])
    sp = t1 / t; eff = sp / p
    print(f"{p:>3} {int(r['n']):>10} {t:>12.4f} {sp:>9.2f} {eff:>6.0%}")
PY
