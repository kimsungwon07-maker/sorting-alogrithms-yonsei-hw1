#include "workload.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

const char *pattern_names[PATTERN_COUNT] = {
    "random", "ascending", "descending", "duplicates", "equal"
};

void *checkedArray(size_t n, size_t size) {
    if (!size || n > SIZE_MAX / size) {
        fputs("workload: invalid allocation size\n", stderr);
        exit(EXIT_FAILURE);
    }
    void *p = malloc((n ? n : 1) * size);
    if (!p) {
        fputs("workload: allocation failed\n", stderr);
        exit(EXIT_FAILURE);
    }
    return p;
}

int compareKey(const void *a, const void *b) {
    int x = ((const Record *)a)->key, y = ((const Record *)b)->key;
    return (x > y) - (x < y);
}

int compareKeyDescending(const void *a, const void *b) { return compareKey(b, a); }

static uint32_t random32(uint32_t *s) {
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

void generate(Record *a, size_t n, Pattern p, uint32_t seed) {
    if (n > INT_MAX) {
        fputs("workload: n exceeds key range\n", stderr);
        exit(EXIT_FAILURE);
    }
    uint32_t state = seed ? seed : 1;
    for (size_t i = 0; i < n; ++i) {
        switch (p) {
        case RANDOM:
        case ASCENDING: a[i].key = (int)i; break;
        case DESCENDING: a[i].key = (int)(n - i); break;
        case DUPLICATES: a[i].key = (int)(random32(&state) % 16); break;
        case EQUAL: a[i].key = 7; break;
        default: exit(EXIT_FAILURE);
        }
        a[i].tag = i;
    }
    if (p == RANDOM) {
        for (size_t i = n; i > 1; --i) {
            size_t j = random32(&state) % i;
            int t = a[i - 1].key;
            a[i - 1].key = a[j].key;
            a[j].key = t;
        }
    }
}

int validate(const Record *input, const Record *output, size_t n,
             SortCompare cmp, int *stable) {
    unsigned char *seen = checkedArray(n, 1);
    for (size_t i = 0; i < n; ++i) seen[i] = 0;
    int ok = 1;
    *stable = 1;
    for (size_t i = 0; i < n; ++i) {
        size_t t = output[i].tag;
        if (t >= n || seen[t] || output[i].key != input[t].key) {
            ok = 0;
            break;
        }
        seen[t] = 1;
        if (i) {
            int order = cmp(&output[i - 1], &output[i]);
            if (order > 0) { ok = 0; break; }
            if (order == 0 && output[i - 1].tag > t) *stable = 0;
        }
    }
    free(seen);
    return ok;
}
