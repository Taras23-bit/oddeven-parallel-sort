# Makefile — Паралельне сортування Odd-Even Sort (OpenMP)
CC      = gcc
CFLAGS  = -fopenmp -O2 -Wall -Isrc
BIN     = oddeven_sort sequential test_oddeven

.PHONY: all check test bench clean

all: $(BIN)

# Паралельний CLI
oddeven_sort: src/oddeven.c src/oddeven_sort.c
	$(CC) $(CFLAGS) $^ -o $@

# Послідовний baseline
sequential: src/oddeven.c src/sequential.c
	$(CC) $(CFLAGS) $^ -o $@

# Тести
test_oddeven: src/oddeven.c tests/test_oddeven.c
	$(CC) $(CFLAGS) $^ -o $@

# Наскрізний прогін: 1 млн чисел на 4 потоках із перевіркою
check: oddeven_sort
	OMP_NUM_THREADS=4 ./oddeven_sort --size 1000000 --check

# Запустити тести
test: test_oddeven
	./test_oddeven

# Бенчмарк speedup/efficiency
bench: oddeven_sort
	SIZE=200000 THREADS="1 2 4 8" bash scripts/bench.sh

clean:
	rm -f $(BIN) results.csv
