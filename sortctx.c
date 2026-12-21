#include "sortctx.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void allocationFailure(void) {
    fputs("sort: auxiliary allocation failed or size overflow\n", stderr);
    exit(EXIT_FAILURE);
}

void *sortAlloc(SortCtx *c, size_t count, size_t size) {
    if (size == 0 || count == 0 || count > SIZE_MAX / size)
        allocationFailure();
    size_t bytes = count * size;
    if (bytes > SIZE_MAX - c->aux_bytes) allocationFailure();
    void *p = malloc(bytes);
    if (!p) allocationFailure();
    c->aux_bytes += bytes;
    if (c->stats && c->aux_bytes > c->stats->peak_extra_bytes)
        c->stats->peak_extra_bytes = c->aux_bytes;
    return p;
}

void sortFree(SortCtx *c, void *p, size_t count, size_t size) {
    if (!p) return;
    assert(count * size <= c->aux_bytes);
    c->aux_bytes -= count * size;
    free(p);
}

int sortBegin(SortCtx *c, void *base, size_t n, size_t size,
              SortCompare cmp, SortStats *stats) {
    if (stats) *stats = (SortStats){0};
    *c = (SortCtx){.base = base, .n = n, .size = size,
                   .cmp = cmp, .stats = stats};
    if (n < 2) return 0;
    if (!base || !cmp || !size || n > SIZE_MAX / size) {
        fputs("sort: invalid arguments\n", stderr);
        exit(EXIT_FAILURE);
    }
    c->tmp = sortAlloc(c, 1, size);
    return 1;
}

void sortEnd(SortCtx *c) {
    sortFree(c, c->tmp, 1, c->size);
    c->tmp = NULL;
    assert(c->aux_bytes == 0);
}

void *sortElemAt(SortCtx *c, size_t i) {
    assert(i < c->n);
    return c->base + i * c->size;
}

void sortMove(SortCtx *c, void *dst, const void *src) {
    if (dst == src) return;
    memmove(dst, src, c->size);
    if (c->stats) ++c->stats->moves;
}

int sortCompareValues(SortCtx *c, const void *a, const void *b) {
    if (c->stats) ++c->stats->comparisons;
    return c->cmp(a, b);
}

int sortCompareAt(SortCtx *c, size_t i, size_t j) {
    return sortCompareValues(c, sortElemAt(c, i), sortElemAt(c, j));
}

int sortCompareTmp(SortCtx *c, size_t i) {
    return sortCompareValues(c, sortElemAt(c, i), c->tmp);
}
