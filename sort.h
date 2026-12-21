#ifndef SORT_H
#define SORT_H

#include <stddef.h>

typedef int (*SortCompare)(const void *a, const void *b);
typedef struct {
    size_t comparisons;
    size_t moves;
    size_t peak_extra_bytes; /* peak explicitly allocated auxiliary heap */
} SortStats;

/* All three sort functions use the original generic interface.
 * cmp must define a consistent order. stats may be NULL.
 * n < 2 is a no-op. Allocation failure for valid inputs is fatal. */
void shellSort(void *base, size_t n, size_t size, SortCompare cmp, SortStats *stats);
void quickSort(void *base, size_t n, size_t size, SortCompare cmp, SortStats *stats);
void cubeSort(void *base, size_t n, size_t size, SortCompare cmp, SortStats *stats);

#endif
