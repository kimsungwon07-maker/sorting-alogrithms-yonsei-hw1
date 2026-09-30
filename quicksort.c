#include "sort.h"
#include "sortctx.h"

static void swapAt(SortCtx* c, size_t i, size_t j)
{
    if (i == j) {
        return;
    }

    sortMove(c, c->tmp, sortElemAt(c, i));
    sortMove(c, sortElemAt(c, i), sortElemAt(c, j));
    sortMove(c, sortElemAt(c, j), c->tmp);
}

static size_t partition(
    SortCtx* c,
    size_t lo,
    size_t hi
) {
    size_t pivot = hi - 1;
    size_t boundary = lo;

    sortMove(c, c->tmp, sortElemAt(c, pivot));

    for (size_t i = lo; i < pivot; ++i) {
        if (sortCompareTmp(c, i) <= 0) {
            swapAt(c, i, boundary);
            ++boundary;
        }
    }

    swapAt(c, boundary, pivot);

    return boundary;
}

static void quickSortRange(
    SortCtx* c,
    size_t lo,
    size_t hi
) {
    if (hi - lo < 2) {
        return;
    }

    size_t pivot = partition(c, lo, hi);

    quickSortRange(c, lo, pivot);
    quickSortRange(c, pivot + 1, hi);
}

void quickSort(
    void* base,
    size_t n,
    size_t size,
    SortCompare cmp,
    SortStats* stats
) {
    SortCtx c;

    if (!sortBegin(&c, base, n, size, cmp, stats)) {
        return;
    }

    quickSortRange(&c, 0, n);

    sortEnd(&c);
}