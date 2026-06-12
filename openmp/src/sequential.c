/*
 * CLI послідовного Odd-Even Sort — навчальний baseline.
 * Алгоритм у src/oddeven.c (odd_even_sort_seq). Складність O(n^2).
 *
 * Запуск: ./sequential --size 100000 [--check] [--csv]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "oddeven.h"

static int cmp_elem(const void *a, const void *b) {
    elem_t x = *(const elem_t *)a, y = *(const elem_t *)b;
    return (x > y) - (x < y);
}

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
    for (long i = 0; i < n; ++i) { a[i] = (elem_t)rand() / (elem_t)RAND_MAX; if (check) orig[i] = a[i]; }

    struct timespec ts0, ts1;
    clock_gettime(CLOCK_MONOTONIC, &ts0);
    odd_even_sort_seq(a, n);
    clock_gettime(CLOCK_MONOTONIC, &ts1);
    double elapsed = (ts1.tv_sec - ts0.tv_sec) + (ts1.tv_nsec - ts0.tv_nsec) / 1e9;

    if (csv) {
        printf("1,%ld,%.6f\n", n, elapsed);
    } else {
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
