#define _POSIX_C_SOURCE 200809L
#include "workload.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double timestamp(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

int main(void) {
    const size_t sizes[] = {100, 1000, 5000, 10000};
    const unsigned repetitions = 3;

    puts("algorithm,pattern,n,repetitions,mean_time_ms,mean_comparisons,mean_moves,peak_extra_heap_bytes,stable_runs");
    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        size_t n = sizes[s];
        Record *input = checkedArray(n, sizeof *input);
        Record *output = checkedArray(n, sizeof *output);
        for (int p = RANDOM; p <= DUPLICATES; ++p) {
            double seconds[ALGORITHM_COUNT] = {0};
            double comparisons[ALGORITHM_COUNT] = {0}, moves[ALGORITHM_COUNT] = {0};
            size_t peak[ALGORITHM_COUNT] = {0};
            unsigned stable_runs[ALGORITHM_COUNT] = {0};
            for (unsigned r = 0; r < repetitions; ++r) {
                generate(input, n, (Pattern)p, 20260930u + 7919u*r);
                /* Rotate order to reduce systematic first/last-run bias. */
                for (size_t j = 0; j < ALGORITHM_COUNT; ++j) {
                    size_t k = (j + r) % ALGORITHM_COUNT;
                    memcpy(output, input, n * sizeof *output);
                    SortStats stats;
                    double t0 = timestamp();
                    algorithms[k].fn(output, n, sizeof *output, compareKey, &stats);
                    double t1 = timestamp();
                    int stable;
                    if (!validate(input, output, n, compareKey, &stable) ||
                        (k == 2 && !stable)) {
                        fprintf(stderr, "FAIL: %s %s n=%zu\n",
                                algorithms[k].name, pattern_names[p], n);
                        return EXIT_FAILURE;
                    }
                    seconds[k] += t1 - t0;
                    comparisons[k] += (double)stats.comparisons;
                    moves[k] += (double)stats.moves;
                    if (stats.peak_extra_bytes > peak[k]) peak[k] = stats.peak_extra_bytes;
                    stable_runs[k] += (unsigned)stable;
                }
            }
            for (size_t k = 0; k < ALGORITHM_COUNT; ++k)
                printf("%s,%s,%zu,%u,%.8f,%.2f,%.2f,%zu,%u\n",
                       algorithms[k].name, pattern_names[p], n, repetitions,
                       1000 * seconds[k] / repetitions, comparisons[k] / repetitions,
                       moves[k] / repetitions, peak[k], stable_runs[k]);
        }
        free(output);
        free(input);
    }
    return EXIT_SUCCESS;
}
