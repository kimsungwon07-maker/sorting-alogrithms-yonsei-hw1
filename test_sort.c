#include "workload.h"
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static size_t checks[ALGORITHM_COUNT], unstable[ALGORITHM_COUNT];

static void testCase(const Record *input, size_t n, SortCompare cmp, int nullstats) {
    Record *out = checkedArray(n, sizeof *out);
    for (size_t k = 0; k < ALGORITHM_COUNT; ++k) {
        memcpy(out, input, n * sizeof *out);
        SortStats stats = {123, 123, 123};
        algorithms[k].fn(out, n, sizeof *out, cmp, nullstats ? NULL : &stats);
        int stable;
        if (!validate(input, out, n, cmp, &stable) ||
            (k == 2 && !stable) ||
            (!nullstats && n < 2 && (stats.comparisons || stats.moves || stats.peak_extra_bytes)) ||
            (!nullstats && n > 1 && stats.peak_extra_bytes < sizeof *out)) {
            fprintf(stderr, "FAIL: %s, n=%zu, stable=%d\n", algorithms[k].name, n, stable);
            exit(EXIT_FAILURE);
        }
        ++checks[k];
        if (!stable) ++unstable[k];
    }
    free(out);
}

static int compareInt(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int compareString(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

static void testGeneric(void) {
    const int ints[] = {INT_MAX, 1, -5, 1, INT_MIN, 0, 3};
    int expected[sizeof ints / sizeof ints[0]], out[sizeof ints / sizeof ints[0]];
    memcpy(expected, ints, sizeof ints);
    qsort(expected, sizeof ints / sizeof ints[0], sizeof(int), compareInt);
    const char strings[][8] = {"kiwi", "a", "pear", "a", "banana", "z"};
    char want[6][8], got[6][8];
    memcpy(want, strings, sizeof strings);
    qsort(want, 6, 8, compareString);
    for (size_t k = 0; k < ALGORITHM_COUNT; ++k) {
        SortStats stats;
        memcpy(out, ints, sizeof ints);
        algorithms[k].fn(out, sizeof ints / sizeof ints[0], sizeof(int), compareInt, &stats);
        if (memcmp(out, expected, sizeof out) != 0) exit(EXIT_FAILURE);
        ++checks[k];
        memcpy(got, strings, sizeof strings);
        algorithms[k].fn(got, 6, 8, compareString, NULL);
        if (memcmp(got, want, sizeof got) != 0) exit(EXIT_FAILURE);
        ++checks[k];
        algorithms[k].fn(NULL, 0, sizeof(int), compareInt, &stats);
        if (stats.comparisons || stats.moves || stats.peak_extra_bytes) exit(EXIT_FAILURE);
        ++checks[k];
    }
}

int main(void) {
    /* The smallest arrays, with every possible duplicate pattern. */
    Record small[7];
    size_t cases = 1;
    for (size_t n = 0; n <= 7; ++n) {
        for (size_t v = 0; v < cases; ++v) {
            size_t x = v;
            for (size_t i = 0; i < n; ++i) {
                small[i] = (Record){(int)(x % 3) - 1, i};
                x /= 3;
            }
            testCase(small, n, compareKey, 0);
        }
        cases *= 3;
    }
    const size_t sizes[] = {8, 9, 63, 64, 65, 129, 1024, 4096};
    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        size_t n = sizes[s];
        Record *input = checkedArray(n, sizeof *input);
        for (int p = 0; p < PATTERN_COUNT; ++p) {
            generate(input, n, (Pattern)p, 20260930u);
            testCase(input, n, compareKey, 0);
            testCase(input, n, compareKeyDescending, 1);
        }
        free(input);
    }
    /* The exact previous quicksort failure. */
    const Record pivot_case[] = {{3,0}, {0,1}, {1,2}, {2,3}};
    testCase(pivot_case, 4, compareKey, 0);

    testGeneric();
    for (size_t k = 0; k < ALGORITHM_COUNT; ++k)
        printf("PASS %-12s: %zu cases; %zu unstable cases observed\n",
               algorithms[k].name, checks[k], unstable[k]);
    puts("PASS: ascending/descending, permutation, duplicate tags, boundary sizes, NULL stats, int and strings vs qsort");
    return 0;
}
