/* Інтерфейс паралельного Odd-Even Transposition Sort (OpenMP). */
#ifndef ODDEVEN_H
#define ODDEVEN_H

typedef double elem_t;

/* Сортує масив a[0..n-1] на місці за зростанням (паралельно, OpenMP). */
void odd_even_sort_omp(elem_t *a, long n);

/* Послідовний еталонний варіант (для порівняння/тестів). */
void odd_even_sort_seq(elem_t *a, long n);

#endif
