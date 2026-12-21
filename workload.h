#ifndef WORKLOAD_H
#define WORKLOAD_H

#include "sort.h"
#include <stdint.h>

typedef struct {
    int key;
    size_t tag;
} Record;

typedef void (*SortFn)(void *, size_t, size_t, SortCompare, SortStats *);
typedef struct { const char *name; SortFn fn; } Algorithm;
static const Algorithm algorithms[] = {
    {"shell", shellSort}, {"quick", quickSort}, {"cube_variant", cubeSort}
};
enum { ALGORITHM_COUNT = sizeof algorithms / sizeof algorithms[0] };

typedef enum { RANDOM, ASCENDING, DESCENDING, DUPLICATES, EQUAL, PATTERN_COUNT } Pattern;
extern const char *pattern_names[PATTERN_COUNT];

int compareKey(const void *a, const void *b);
int compareKeyDescending(const void *a, const void *b);
void generate(Record *a, size_t n, Pattern p, uint32_t seed);
/* Checks order AND permutation (original tag->key), reports stability separately. */
int validate(const Record *input, const Record *output, size_t n,
             SortCompare cmp, int *stable);
void *checkedArray(size_t n, size_t size);

#endif
