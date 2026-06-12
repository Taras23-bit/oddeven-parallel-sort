/*
 * Профілювання Odd-Even Sort (OpenMP).
 * Окремо міряє:
 *   t_compute — сумарний час корисних порівнянь/обмінів у паралельних циклах;
 *   t_total   — повний час алгоритму (включно з накладними витратами на
 *               створення й синхронізацію потоків у кожній з n фаз).
 * Різниця t_total - t_compute показує «вартість паралелізму» — саме вона
 * пояснює, чому загальний speedup на одному вузлі може бути < 1.
 *
 * Запуск: OMP_NUM_THREADS=4 ./profile_phases --size 30000
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

typedef double elem_t;

int main(int argc, char **argv) {
    long n = 30000; unsigned seed = 42;
    for (int i = 1; i < argc; ++i) {
        if      (!strcmp(argv[i], "--size") && i + 1 < argc) n    = atol(argv[++i]);
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) seed = (unsigned)atol(argv[++i]);
    }

    elem_t *a = malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    srand(seed);
    for (long i = 0; i < n; ++i) a[i] = (elem_t)rand() / (elem_t)RAND_MAX;

    int threads = omp_get_max_threads();
    double t_compute = 0.0;

    double total0 = omp_get_wtime();
    for (long phase = 0; phase < n; ++phase) {
        long start = phase % 2;
        long pairs = (n - start) / 2;

        double c0 = omp_get_wtime();
        #pragma omp parallel for schedule(static)
        for (long k = 0; k < pairs; ++k) {
            long i = start + 2 * k;
            if (a[i] > a[i + 1]) { elem_t t = a[i]; a[i] = a[i+1]; a[i+1] = t; }
        }
        double c1 = omp_get_wtime();
        t_compute += (c1 - c0);
    }
    double t_total = omp_get_wtime() - total0;

    printf("threads=%d, n=%ld\n", threads, n);
    printf("t_total   = %.6f c\n", t_total);
    printf("t_compute = %.6f c (корисна робота в паралельних циклах)\n", t_compute);
    printf("overhead  = %.6f c (синхронізація/запуск потоків)\n", t_total - t_compute);
    printf("CSV: %d,%ld,%.6f,%.6f\n", threads, n, t_compute, t_total);

    free(a);
    return 0;
}
