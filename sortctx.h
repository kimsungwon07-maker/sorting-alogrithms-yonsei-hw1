#ifndef SORTCTX_H
#define SORTCTX_H

#include "sort.h"

typedef struct {
    unsigned char *base;
    size_t n, size;
    SortCompare cmp;
    SortStats *stats;
    unsigned char *tmp;
    size_t aux_bytes;
} SortCtx;

int sortBegin(SortCtx *c, void *base, size_t n, size_t size,
              SortCompare cmp, SortStats *stats);
void sortEnd(SortCtx *c);
void *sortElemAt(SortCtx *c, size_t i);
void sortMove(SortCtx *c, void *dst, const void *src);
int sortCompareAt(SortCtx *c, size_t i, size_t j);
int sortCompareTmp(SortCtx *c, size_t i);

/* Also used for comparisons and allocation in auxiliary cube buckets. */
int sortCompareValues(SortCtx *c, const void *a, const void *b);
void *sortAlloc(SortCtx *c, size_t count, size_t size);
void sortFree(SortCtx *c, void *p, size_t count, size_t size);

#endif
