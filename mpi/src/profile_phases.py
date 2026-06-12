"""Профілювання складових паралельного Odd-Even Sort.

Розділяє загальний час на дві частини:
  * t_local  — початкове локальне сортування підмасиву (паралельна частина,
               має спадати зі зростанням p);
  * t_phases — p фаз обміну та злиття з сусідами (комунікаційна частина,
               критичний шлях якої містить доданок O(n), що НЕ спадає з p).

Вивід (рядок CSV на корені): p,n,t_local,t_phases,t_total

Запуск:
    mpirun -np 4 python src/profile_phases.py --size 8000000
"""

from __future__ import annotations

import argparse

import numpy as np
from mpi4py import MPI

from oddeven_sort import (
    DTYPE,
    MPI_DTYPE,
    compare_split,
    displacements,
    distribution_counts,
)


def main() -> int:
    parser = argparse.ArgumentParser(description="Profile Odd-Even Sort phases")
    parser.add_argument("--size", type=int, default=8_000_000)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()

    comm = MPI.COMM_WORLD
    rank, size = comm.Get_rank(), comm.Get_size()
    n = args.size

    counts = distribution_counts(n, size)
    disp = displacements(counts)
    data = np.random.default_rng(args.seed).random(n).astype(DTYPE) if rank == 0 else None
    local = np.empty(int(counts[rank]), dtype=DTYPE)
    comm.Scatterv([data, counts, disp, MPI_DTYPE], [local, MPI_DTYPE], root=0)

    comm.Barrier()
    t0 = MPI.Wtime()
    local = np.sort(local)
    t1 = MPI.Wtime()
    for phase in range(size):
        partner = rank + 1 if (phase + rank) % 2 == 0 else rank - 1
        if 0 <= partner < size:
            local = compare_split(local, partner, int(counts[partner]),
                                  keep_low=rank < partner, comm=comm)
    t2 = MPI.Wtime()

    t_local = comm.reduce(t1 - t0, op=MPI.MAX, root=0)
    t_phases = comm.reduce(t2 - t1, op=MPI.MAX, root=0)
    if rank == 0:
        print(f"{size},{n},{t_local:.6f},{t_phases:.6f},{t_local + t_phases:.6f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
