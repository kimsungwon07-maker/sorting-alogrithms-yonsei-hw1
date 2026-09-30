#include "sort.h"
#include "sortctx.h"
static void shellInsert(
    SortCtx* c,
    size_t lo,
    size_t hi,
    size_t gap,
    size_t residue
) {
    size_t first = lo + residue;

    if (first >= hi || gap > hi - first) {
        return;
    }

    for (size_t i = first + gap; i < hi; i += gap) {
        if (sortCompareAt(c, i - gap, i) <= 0) {
            continue;
        }

        sortMove(c, c->tmp, sortElemAt(c, i));

        size_t j = i;

        while (j >= first + gap &&
            sortCompareTmp(c, j - gap) > 0) {
            sortMove(
                c,
                sortElemAt(c, j),
                sortElemAt(c, j - gap)
            );
            j -= gap;
        }

        sortMove(c, sortElemAt(c, j), c->tmp);
    }
}

void shellSort(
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

    for (size_t gap = n / 2; gap > 0; gap /= 2) {
        for (size_t residue = 0;
            residue < gap && residue < n;
            ++residue) {
            shellInsert(&c, 0, n, gap, residue);
        }
    }

    sortEnd(&c);
}