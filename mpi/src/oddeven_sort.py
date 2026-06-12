"""Паралельне сортування методом Odd-Even Transposition Sort (mpi4py).

Алгоритм (модель compare-split, Grama et al.):
    1. Масив із n елементів розподіляється між p процесами (Scatterv).
    2. Кожен процес сортує свій локальний підмасив (np.sort).
    3. Виконується p фаз. У кожній фазі процес обмінюється підмасивом
       із сусідом (Sendrecv), зливає два відсортовані масиви і залишає
       свою половину: процес із меншим рангом — меншу, з більшим — більшу.
    4. Після p фаз глобальний масив відсортований; результат збирається
       на корені (Gatherv).

Запуск:
    mpirun -np 4 python src/oddeven_sort.py --size 1000000 --check
"""

from __future__ import annotations

import argparse

import numpy as np
from mpi4py import MPI

# Тип даних, що сортуємо. float64 ↔ MPI.DOUBLE — без ручного мапінгу типів.
DTYPE = np.float64
MPI_DTYPE = MPI.DOUBLE


def distribution_counts(n: int, p: int) -> np.ndarray:
    """Скільки елементів дістається кожному з p процесів.

    Рівномірний розподіл: перші (n mod p) процесів отримують на 1 більше.
    Сума завжди дорівнює n, різниця між будь-якими двома — не більша за 1.
    """
    base, rem = divmod(n, p)
    return np.array([base + (1 if i < rem else 0) for i in range(p)], dtype=np.int64)


def displacements(counts: np.ndarray) -> np.ndarray:
    """Зміщення (offset) кожного підмасиву у глобальному масиві — для Scatterv/Gatherv."""
    disp = np.zeros_like(counts)
    if counts.size > 1:
        disp[1:] = np.cumsum(counts)[:-1]
    return disp


def merge_keep(local: np.ndarray, other: np.ndarray, keep_low: bool) -> np.ndarray:
    """Злити два масиви і лишити len(local) елементів, повернувши їх відсортованими.

    keep_low=True  → найменші (для процесу з меншим рангом);
    keep_low=False → найбільші (для процесу з більшим рангом).
    Розмір результату завжди дорівнює local.size, тому розподіл counts
    лишається сталим протягом усіх фаз.

    Використовуємо np.partition (часткове впорядкування, O(m)) аби виділити
    потрібну половину, і сортуємо лише її — це вдвічі дешевше за повне
    сортування об'єднаного масиву.
    """
    k = local.size
    if k == 0:
        return local  # цей процес не тримає жодного елемента (n < p)
    merged = np.concatenate((local, other))
    if keep_low:
        part = np.partition(merged, k - 1)[:k]
    else:
        part = np.partition(merged, merged.size - k)[merged.size - k :]
    part.sort()
    return part


def compare_split(local: np.ndarray, partner: int, partner_count: int,
                  keep_low: bool, comm: MPI.Comm) -> np.ndarray:
    """Обмін підмасивами із сусідом і злиття (фаза compare-split)."""
    recv = np.empty(partner_count, dtype=local.dtype)
    comm.Sendrecv(sendbuf=[local, MPI_DTYPE], dest=partner, sendtag=0,
                  recvbuf=[recv, MPI_DTYPE], source=partner, recvtag=0)
    return merge_keep(local, recv, keep_low)


def parallel_odd_even_sort(local: np.ndarray, comm: MPI.Comm,
                           counts: np.ndarray | None = None) -> np.ndarray:
    """Паралельне odd-even сортування підмасиву `local` у комунікаторі `comm`."""
    rank = comm.Get_rank()
    size = comm.Get_size()

    local = np.sort(local)

    if counts is None:
        mine = np.array([local.size], dtype=np.int64)
        counts = np.empty(size, dtype=np.int64)
        comm.Allgather([mine, MPI.INT64_T], [counts, MPI.INT64_T])

    for phase in range(size):
        # У парних фазах пари (0,1),(2,3)..., у непарних — (1,2),(3,4)...
        partner = rank + 1 if (phase + rank) % 2 == 0 else rank - 1
        if partner < 0 or partner >= size:
            continue
        local = compare_split(local, partner, int(counts[partner]),
                              keep_low=rank < partner, comm=comm)
    return local


def run(n: int, seed: int, comm: MPI.Comm | None = None):
    """Згенерувати дані на корені, відсортувати паралельно, зібрати результат.

    Повертає (на корені) кортеж (result, original, elapsed_seconds);
    на інших процесах — (None, None, elapsed_seconds).
    """
    comm = comm or MPI.COMM_WORLD
    rank = comm.Get_rank()
    size = comm.Get_size()

    counts = distribution_counts(n, size)
    disp = displacements(counts)

    if rank == 0:
        rng = np.random.default_rng(seed)
        data = rng.random(n).astype(DTYPE)
    else:
        data = None

    local = np.empty(int(counts[rank]), dtype=DTYPE)
    comm.Scatterv([data, counts, disp, MPI_DTYPE], [local, MPI_DTYPE], root=0)

    comm.Barrier()
    t0 = MPI.Wtime()
    local = parallel_odd_even_sort(local, comm, counts=counts)
    t1 = MPI.Wtime()
    elapsed = comm.reduce(t1 - t0, op=MPI.MAX, root=0)

    result = np.empty(n, dtype=DTYPE) if rank == 0 else None
    comm.Gatherv([local, MPI_DTYPE], [result, counts, disp, MPI_DTYPE], root=0)

    return result, data, elapsed


def main() -> int:
    parser = argparse.ArgumentParser(description="Parallel Odd-Even Transposition Sort (MPI)")
    parser.add_argument("--size", type=int, default=100_000, help="кількість елементів")
    parser.add_argument("--seed", type=int, default=42, help="seed генератора")
    parser.add_argument("--check", action="store_true", help="перевірити коректність")
    parser.add_argument("--csv", action="store_true", help="вивід рядка CSV: p,n,seconds")
    args = parser.parse_args()

    comm = MPI.COMM_WORLD
    result, original, elapsed = run(args.size, args.seed, comm)

    if comm.Get_rank() == 0:
        p = comm.Get_size()
        if args.csv:
            print(f"{p},{args.size},{elapsed:.6f}")
        else:
            print(f"Процесів (p):       {p}")
            print(f"Елементів (n):      {args.size}")
            print(f"Час сортування:     {elapsed:.6f} c")
        if args.check:
            ok = np.array_equal(result, np.sort(original))
            print(f"Коректність:        {'OK' if ok else 'ПОМИЛКА'}")
            return 0 if ok else 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
