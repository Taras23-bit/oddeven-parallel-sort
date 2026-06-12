"""Послідовні реалізації для верифікації та як базовий рівень (baseline).

Містить «навчальну» послідовну версію Odd-Even Transposition Sort
(O(n^2), для демонстрації самого принципу) і швидкий еталон np.sort,
відносно якого перевіряється коректність паралельного результату.
"""

from __future__ import annotations

import argparse
import time

import numpy as np


def odd_even_sort_sequential(a: np.ndarray) -> np.ndarray:
    """Класичний послідовний odd-even (transposition) sort, O(n^2).

    Наведений для повноти: показує принцип, з якого виростає паралельна
    версія. У бенчмарках як baseline береться запуск паралельного коду
    на одному процесі (-np 1), а не ця функція.
    """
    a = a.copy()
    n = a.size
    sorted_flag = False
    while not sorted_flag:
        sorted_flag = True
        for start in (1, 0):  # спершу непарні пари (1,2)..., потім парні (0,1)...
            for i in range(start, n - 1, 2):
                if a[i] > a[i + 1]:
                    a[i], a[i + 1] = a[i + 1], a[i]
                    sorted_flag = False
    return a


def main() -> int:
    parser = argparse.ArgumentParser(description="Sequential baseline sort")
    parser.add_argument("--size", type=int, default=100_000)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()

    rng = np.random.default_rng(args.seed)
    data = rng.random(args.size)

    t0 = time.perf_counter()
    result = np.sort(data)
    elapsed = time.perf_counter() - t0

    assert np.array_equal(result, np.sort(data))
    print(f"1,{args.size},{elapsed:.6f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
