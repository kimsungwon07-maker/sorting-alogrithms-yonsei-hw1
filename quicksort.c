#include "sort.h"
#include "sortctx.h"

static void swapAt(SortCtx *c, size_t i, size_t j) {
    if (i == j) return;
    sortMove(c, c->tmp, sortElemAt(c, i));
    sortMove(c, sortElemAt(c, i), sortElemAt(c, j));
    sortMove(c, sortElemAt(c, j), c->tmp);
}

/* Lomuto partition. The pivot remains at hi-1 until the final swap;
 * comparing to that slot prevents swapAt from overwriting the pivot. */
static size_t partition(SortCtx *c, size_t lo, size_t hi) {
    size_t pivot = hi - 1;
    size_t boundary = lo;
    for (size_t i = lo; i < pivot; ++i) {
        if (sortCompareAt(c, i, pivot) <= 0) {
            swapAt(c, i, boundary);
            ++boundary;
        }
    }
    swapAt(c, boundary, pivot);
    return boundary;
}

/* Recurse on the smaller half; iterate on the larger half.
 * Same partitions, O(log n) stack even for worst-case pivot choices. */
static void quickSortRange(SortCtx *c, size_t lo, size_t hi) {
    while (hi - lo > 1) {
        size_t p = partition(c, lo, hi);
        if (p - lo < hi - (p + 1)) {
            quickSortRange(c, lo, p);
            lo = p + 1;
        } else {
            quickSortRange(c, p + 1, hi);
            hi = p;
        }
    }
}

void quickSort(void *base, size_t n, size_t size, SortCompare cmp, SortStats *stats) {
    SortCtx c;
    if (!sortBegin(&c, base, n, size, cmp, stats)) return;
    quickSortRange(&c, 0, n);
    sortEnd(&c);
}
