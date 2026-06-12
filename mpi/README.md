# Паралельне сортування — Odd-Even Transposition Sort (MPI)

Реалізація паралельного сортування методом **Odd-Even Transposition Sort**
із використанням **MPI** (бібліотека `mpi4py`). Масив розподіляється між
процесами, кожен сортує свою частину, далі виконується послідовність
*compare-split* обмінів із сусідами до повного впорядкування.

## Структура

```
src/oddeven_sort.py   # паралельний алгоритм + CLI
src/sequential.py     # послідовний baseline і навчальна O(n^2) версія
src/profile_phases.py # профіль складових: локальне сортування vs обмін/злиття
tests/test_oddeven.py # юніт-тести + наскрізний прогін через mpirun
scripts/bench.sh      # вимірювання speedup / efficiency
docs/ZVIT.md          # звіт з лабораторної роботи
Dockerfile, docker-compose.yml, Makefile, .github/workflows/
```

## Запуск (локально)

Потрібні OpenMPI/MPICH та Python 3.11+.

```bash
pip install -r requirements.txt

# Відсортувати 1 000 000 чисел на 4 процесах із перевіркою коректності
mpirun --oversubscribe -np 4 python src/oddeven_sort.py --size 1000000 --check

# Тести
pytest -v

# Бенчмарк прискорення
SIZE=2000000 PROCS="1 2 4 8" bash scripts/bench.sh
```

Через `make`: `make check`, `make test`, `make bench`.

## Запуск у Docker

```bash
docker compose run --rm oddeven   # наскрізний прогін
docker compose run --rm tests     # юніт-тести
docker compose run --rm bench     # speedup / efficiency
```

## Аргументи CLI

| Аргумент   | Призначення                              |
|------------|------------------------------------------|
| `--size N` | кількість елементів (за замовч. 100000)  |
| `--seed S` | seed генератора випадкових чисел         |
| `--check`  | звірити результат з `numpy.sort`         |
| `--csv`    | вивести рядок `p,n,seconds`              |
