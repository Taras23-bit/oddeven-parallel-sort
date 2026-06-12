/*
 * Ядро алгоритму — Odd-Even Transposition Sort.
 * Містить паралельну (OpenMP) і послідовну версії. Без main(),
 * щоб і CLI (oddeven_sort.c), і тести (test_oddeven.c) могли лінкуватися з ним.
 */
#include "oddeven.h"
#include <omp.h>

/* --- Паралельна версія (OpenMP) ---------------------------------- */
void odd_even_sort_omp(elem_t *a, long n) {
    /* n фаз достатньо для повного впорядкування масиву з n елементів. */
    for (long phase = 0; phase < n; ++phase) {
        long start = phase % 2;          /* 0 — парна фаза, 1 — непарна */
        long pairs = (n - start) / 2;    /* кількість пар (i, i+1) у фазі */

        /* Усі пари однієї фази незалежні → порівнюємо їх паралельно. */
        #pragma omp parallel for schedule(static)
        for (long k = 0; k < pairs; ++k) {
            long i = start + 2 * k;
            if (a[i] > a[i + 1]) {
                elem_t tmp = a[i];
                a[i] = a[i + 1];
                a[i + 1] = tmp;
            }
        }
        /* Неявний бар'єр наприкінці parallel for синхронізує фази. */
    }
}

/* --- Послідовна версія (еталон) ---------------------------------- */
void odd_even_sort_seq(elem_t *a, long n) {
    int sorted = 0;
    while (!sorted) {
        sorted = 1;
        for (long i = 0; i + 1 < n; i += 2)
            if (a[i] > a[i + 1]) { elem_t t = a[i]; a[i] = a[i+1]; a[i+1] = t; sorted = 0; }
        for (long i = 1; i + 1 < n; i += 2)
            if (a[i] > a[i + 1]) { elem_t t = a[i]; a[i] = a[i+1]; a[i+1] = t; sorted = 0; }
    }
}
