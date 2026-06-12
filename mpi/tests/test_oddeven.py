"""Юніт-тести паралельного Odd-Even Transposition Sort.

Чисті функції тестуються напряму. Наскрізний паралельний прогін
виконується через підпроцес `mpirun -np 4` і пропускається, якщо
MPI у системі недоступний.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from oddeven_sort import (  # noqa: E402
    distribution_counts,
    displacements,
    merge_keep,
    parallel_odd_even_sort,
)
from sequential import odd_even_sort_sequential  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


# --- Розподіл даних -------------------------------------------------------

@pytest.mark.parametrize("n,p", [(10, 3), (1000, 7), (16, 4), (1, 1), (5, 8)])
def test_distribution_counts_sum(n, p):
    counts = distribution_counts(n, p)
    assert counts.sum() == n
    assert counts.size == p
    assert counts.max() - counts.min() <= 1  # рівномірність


def test_displacements_match_counts():
    counts = distribution_counts(100, 6)
    disp = displacements(counts)
    assert disp[0] == 0
    for i in range(1, counts.size):
        assert disp[i] == disp[i - 1] + counts[i - 1]


# --- compare-split / merge_keep ------------------------------------------

def test_merge_keep_low_keeps_smallest():
    local = np.array([5.0, 1.0, 9.0])
    other = np.array([2.0, 8.0, 3.0])
    out = merge_keep(np.sort(local), np.sort(other), keep_low=True)
    assert np.array_equal(out, np.array([1.0, 2.0, 3.0]))


def test_merge_keep_high_keeps_largest():
    local = np.array([5.0, 1.0, 9.0])
    other = np.array([2.0, 8.0, 3.0])
    out = merge_keep(np.sort(local), np.sort(other), keep_low=False)
    assert np.array_equal(out, np.array([5.0, 8.0, 9.0]))


def test_merge_keep_uneven_sizes():
    local = np.sort(np.array([4.0, 2.0]))
    other = np.sort(np.array([1.0, 3.0, 5.0]))
    out = merge_keep(local, other, keep_low=True)
    assert out.size == local.size
    assert np.array_equal(out, np.array([1.0, 2.0]))


# --- Послідовна навчальна версія -----------------------------------------

def test_sequential_odd_even_matches_numpy():
    rng = np.random.default_rng(0)
    data = rng.random(50)
    assert np.array_equal(odd_even_sort_sequential(data), np.sort(data))


# --- Паралельний алгоритм на одному процесі ------------------------------

def test_parallel_single_process_sorts():
    from mpi4py import MPI

    comm = MPI.COMM_WORLD
    if comm.Get_size() != 1:
        pytest.skip("тест призначений для одного процесу")
    rng = np.random.default_rng(1)
    data = rng.random(200)
    out = parallel_odd_even_sort(data.copy(), comm)
    assert np.array_equal(out, np.sort(data))


# --- Наскрізний паралельний прогін через mpirun --------------------------

@pytest.mark.skipif(shutil.which("mpirun") is None, reason="mpirun недоступний")
@pytest.mark.parametrize("procs,size", [(4, 5000), (3, 4001), (2, 1)])
def test_mpirun_end_to_end(procs, size):
    cmd = [
        "mpirun", "--oversubscribe", "-np", str(procs),
        sys.executable, str(ROOT / "src" / "oddeven_sort.py"),
        "--size", str(size), "--check",
    ]
    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    assert proc.returncode == 0, proc.stderr
    assert "Коректність:        OK" in proc.stdout, proc.stdout
