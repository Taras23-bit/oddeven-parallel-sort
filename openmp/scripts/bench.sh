#!/usr/bin/env bash
# Бенчмарк speedup/efficiency для Odd-Even Sort (OpenMP).
# Запускає сортування SIZE елементів на різній кількості потоків (THREADS),
# збирає час у results.csv і друкує таблицю прискорення.
#
# Використання:
#   SIZE=200000 THREADS="1 2 4 8" bash scripts/bench.sh
set -euo pipefail

SIZE="${SIZE:-200000}"
THREADS="${THREADS:-1 2 4 8}"
SEED="${SEED:-42}"
BIN=./oddeven_sort

# зібрати, якщо бінарника немає
if [ ! -x "$BIN" ]; then
    gcc -fopenmp -O2 -Wall -Isrc src/oddeven.c src/oddeven_sort.c -o oddeven_sort
fi

echo "# Odd-Even Sort (OpenMP), n=$SIZE" > results.csv
echo "threads,n,seconds" >> results.csv

declare -A T
for th in $THREADS; do
    echo ">> threads=$th, n=$SIZE ..."
    line=$(OMP_NUM_THREADS="$th" "$BIN" --size "$SIZE" --seed "$SEED" --csv)
    echo "$line" >> results.csv
    T[$th]=$(echo "$line" | cut -d, -f3)
done

# таблиця speedup/efficiency відносно першого значення THREADS
base_th=$(echo $THREADS | awk '{print $1}')
t1=${T[$base_th]}

echo
printf "  %-8s %-12s %-10s %-8s\n" "threads" "T(p), c" "Speedup" "Eff."
printf "  %s\n" "----------------------------------------"
for th in $THREADS; do
    tp=${T[$th]}
    sp=$(awk -v a="$t1" -v b="$tp" 'BEGIN{ printf "%.2f", a/b }')
    ef=$(awk -v s="$sp" -v p="$th" 'BEGIN{ printf "%.0f", (s/p)*100 }')
    printf "  %-8s %-12s %-10s %s%%\n" "$th" "$tp" "$sp" "$ef"
done
