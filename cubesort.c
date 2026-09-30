#include "sort.h"
#include "sortctx.h"

typedef struct CubeBucket {
    size_t begin;
    size_t count;
    size_t capacity;
} CubeBucket;

typedef struct {
    CubeBucket* bucket;
    size_t count;
    size_t capacity;
} CubeAxis;

static size_t lowerBound(
    SortCtx* c,
    size_t lo,
    size_t hi
) {
    size_t first = lo;
    size_t last = hi;

    while (first < last) {
        size_t mid = first + (last - first) / 2;

        if (sortCompareTmp(c, mid) <= 0) {
            first = mid + 1;
        }
        else {
            last = mid;
        }
    }

    return first;
}

static void insertAt(
    SortCtx* c,
    size_t pos,
    size_t hi
) {
    if (pos == hi) {
        return;
    }

    sortMove(c, c->tmp, sortElemAt(c, hi));

    for (size_t i = hi; i > pos; --i) {
        sortMove(
            c,
            sortElemAt(c, i),
            sortElemAt(c, i - 1)
        );
    }

    sortMove(c, sortElemAt(c, pos), c->tmp);
}

static void cubePartition(
    SortCtx* c,
    size_t lo,
    size_t hi
) {
    if (hi - lo < 2) {
        return;
    }

    size_t mid = lo + (hi - lo) / 2;

    sortMove(c, c->tmp, sortElemAt(c, mid));

    size_t cut = lowerBound(c, lo, mid);

    insertAt(c, cut, mid);

    cubePartition(c, lo, mid);
    cubePartition(c, mid, hi);
}

void cubeSort(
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

    cubePartition(&c, 0, n);

    sortEnd(&c);
}