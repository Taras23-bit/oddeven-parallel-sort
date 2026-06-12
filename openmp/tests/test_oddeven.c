/*
 * Юніт-тести для паралельного Odd-Even Sort (OpenMP).
 * Компілюється з -fopenmp. Повертає 0, якщо всі тести пройшли.
 *
 * Перевіряє:
 *  - коректність сортування для різних n і різної кількості потоків;
 *  - крайові випадки (n = 0, 1, 2, 3);
 *  - стабільність результату незалежно від OMP_NUM_THREADS;
 *  - вже відсортований і зворотно відсортований вхід.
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

static int is_sorted_eq_ref(elem_t *a, elem_t *orig, long n) {
    elem_t *ref = malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    memcpy(ref, orig, (size_t)n * sizeof(elem_t));
    qsort(ref, (size_t)n, sizeof(elem_t), cmp_elem);
    int ok = 1;
    for (long i = 0; i < n; ++i) if (a[i] != ref[i]) { ok = 0; break; }
    free(ref);
    return ok;
}

static int passed = 0, failed = 0;
static void check(const char *name, int cond) {
    if (cond) { passed++; printf("  [PASS] %s\n", name); }
    else      { failed++; printf("  [FAIL] %s\n", name); }
}

/* сортуємо випадковий масив розміру n на th потоках і звіряємо з qsort */
static int run_case(long n, int th) {
    omp_set_num_threads(th);
    elem_t *a = malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    elem_t *o = malloc((size_t)(n ? n : 1) * sizeof(elem_t));
    srand(12345);
    for (long i = 0; i < n; ++i) { a[i] = (elem_t)rand() / RAND_MAX; o[i] = a[i]; }
    odd_even_sort_omp(a, n);
    int ok = is_sorted_eq_ref(a, o, n);
    free(a); free(o);
    return ok;
}

int main(void) {
    printf("== Тести Odd-Even Sort (OpenMP) ==\n");

    /* різні розміри на 4 потоках */
    check("n=1000, threads=4",  run_case(1000, 4));
    check("n=5000, threads=4",  run_case(5000, 4));
    check("n=4001, threads=4",  run_case(4001, 4));   /* непарний розмір */
    check("n=10000, threads=4", run_case(10000, 4));

    /* той самий масив — різна кількість потоків дає той самий результат */
    check("n=2000, threads=1",  run_case(2000, 1));
    check("n=2000, threads=2",  run_case(2000, 2));
    check("n=2000, threads=8",  run_case(2000, 8));

    /* крайові випадки */
    check("n=0",  run_case(0, 4));
    check("n=1",  run_case(1, 4));
    check("n=2",  run_case(2, 4));
    check("n=3",  run_case(3, 4));

    /* вже відсортований і зворотний вхід */
    {
        long n = 1000; omp_set_num_threads(4);
        elem_t *a = malloc(n * sizeof(elem_t)), *o = malloc(n * sizeof(elem_t));
        for (long i = 0; i < n; ++i) { a[i] = (elem_t)i; o[i] = a[i]; }
        odd_even_sort_omp(a, n);
        check("вже відсортований", is_sorted_eq_ref(a, o, n));
        for (long i = 0; i < n; ++i) { a[i] = (elem_t)(n - i); o[i] = a[i]; }
        odd_even_sort_omp(a, n);
        check("зворотний порядок", is_sorted_eq_ref(a, o, n));
        free(a); free(o);
    }

    printf("\nПройдено: %d, провалено: %d\n", passed, failed);
    printf(failed == 0 ? "ВСІ ТЕСТИ ПРОЙШЛИ\n" : "Є ПОМИЛКИ\n");
    return failed == 0 ? 0 : 1;
}
