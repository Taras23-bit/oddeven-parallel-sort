/*
 * CLI для паралельного Odd-Even Sort (OpenMP).
 * Сам алгоритм — у src/oddeven.c (функція odd_even_sort_omp).
 *
 * Запуск:
 *   OMP_NUM_THREADS=4 ./oddeven_sort --size 1000000 --check
 *
 * Аргументи:
 *   --size N   кількість елементів (за замовч. 100000)
 *   --seed S   seed генератора
 *   --check    звірити результат із qsort
 *   --csv      вивести рядок threads,n,seconds
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include "oddeven.h"

static int cmp_elem(const void *a, const void *b) {
    elem_t x = *(const elem_t *)a, y = *(const elem_t *)b;
    return (x > y) - (x < y);
}

/* Перевірка: відсортований масив збігається з еталоном qsort. */
static int verify(const elem_t *sorted, const elem_t *original, long n) {
    elem_t *ref = (elem_t *)malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    if (!ref) return 0;
    memcpy(ref, original, (size_t)n * sizeof(elem_t));
    qsort(ref, (size_t)n, sizeof(elem_t), cmp_elem);
    int ok = 1;
    for (long i = 0; i < n; ++i) if (sorted[i] != ref[i]) { ok = 0; break; }
    free(ref);
    return ok;
}

int main(int argc, char **argv) {
    long n = 100000; unsigned seed = 42; int check = 0, csv = 0;

    for (int i = 1; i < argc; ++i) {
        if      (!strcmp(argv[i], "--size") && i + 1 < argc) n    = atol(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = (unsigned)atol(argv[++i]);
        else if (!strcmp(argv[i], "--check"))                check = 1;
        else if (!strcmp(argv[i], "--csv"))                  csv   = 1;
    }

    elem_t *a    = (elem_t *)malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    elem_t *orig = check ? (elem_t *)malloc((size_t)(n ? n : 1) * sizeof(elem_t)) : NULL;
    if (!a || (check && !orig)) { fprintf(stderr, "Недостатньо пам'яті\n"); return 2; }

    srand(seed);
    for (long i = 0; i < n; ++i) {
        a[i] = (elem_t)rand() / (elem_t)RAND_MAX;
        if (check) orig[i] = a[i];
    }

    int threads = omp_get_max_threads();

    double t0 = omp_get_wtime();
    odd_even_sort_omp(a, n);
    double t1 = omp_get_wtime();
    double elapsed = t1 - t0;

    if (csv) {
        printf("%d,%ld,%.6f\n", threads, n, elapsed);
    } else {
        printf("Потоків (threads):  %d\n", threads);
        printf("Елементів (n):      %ld\n", n);
        printf("Час сортування:     %.6f с\n", elapsed);
        if (check) {
            int ok = verify(a, orig, n);
            printf("Коректність:        %s\n", ok ? "OK" : "ПОМИЛКА");
            free(a); if (orig) free(orig);
            return ok ? 0 : 1;
        }
    }

    free(a); if (orig) free(orig);
    return 0;
}
