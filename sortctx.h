#ifndef SORTCTX_H
#define SORTCTX_H

#include <stddef.h>
#include "sort.h"

typedef struct {
    unsigned char* base;
    size_t n;
    size_t size;
    SortCompare cmp;
    SortStats* stats;
    unsigned char* tmp;
} SortCtx;

int sortBegin(SortCtx* c, void* base, size_t n, size_t size,
    SortCompare cmp, SortStats* stats);

void sortEnd(SortCtx* c);

void* sortElemAt(SortCtx* c, size_t i);

void sortMove(SortCtx* c, void* dst, const void* src);

int sortCompareAt(SortCtx* c, size_t i, size_t j);

int sortCompareTmp(SortCtx* c, size_t i);

#endif