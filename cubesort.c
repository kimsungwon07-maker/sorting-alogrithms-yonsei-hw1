#include "sort.h"
#include "sortctx.h"
#include <assert.h>
#include <string.h>

/*
 * Independently implemented binary-cube-inspired variant.
 * Three ordered axes: planes -> buckets -> sorted records.
 * The capacity B is a power of two >= max(8, cbrt(n)).
 * Unlike van den Hoven's described version, buckets are kept sorted
 * by insertion instead of sorting an unsorted bucket with quadsort.
 * This is not a copy of or an exact implementation of that version.
 */
typedef struct {
    size_t count;
    unsigned char *data;
} Bucket;

typedef struct {
    size_t count;
    Bucket **buckets;
} Plane;

typedef struct {
    SortCtx *ctx;
    size_t cap;
    size_t count;
    size_t capacity;
    Plane **planes;
} Cube;

static unsigned char *recordAt(const Cube *q, const Bucket *b, size_t i) {
    return b->data + i * q->ctx->size;
}

static Bucket *newBucket(Cube *q) {
    Bucket *b = sortAlloc(q->ctx, 1, sizeof *b);
    b->count = 0;
    b->data = sortAlloc(q->ctx, q->cap + 1, q->ctx->size);
    return b;
}

static Plane *newPlane(Cube *q) {
    Plane *p = sortAlloc(q->ctx, 1, sizeof *p);
    p->count = 0;
    p->buckets = sortAlloc(q->ctx, q->cap + 1, sizeof *p->buckets);
    return p;
}

static const void *bucketMax(const Cube *q, const Bucket *b) {
    assert(b->count);
    return recordAt(q, b, b->count - 1);
}

static const void *planeMax(const Cube *q, const Plane *p) {
    assert(p->count);
    return bucketMax(q, p->buckets[p->count - 1]);
}

/* First child whose maximum is strictly greater than key.
 * If none exists, use the last child. Skipping equal maxima makes
 * insertion stable even when equal keys span multiple buckets/planes. */
static size_t findPlane(Cube *q, const void *key) {
    size_t lo = 0, hi = q->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (sortCompareValues(q->ctx, planeMax(q, q->planes[mid]), key) <= 0)
            lo = mid + 1;
        else hi = mid;
    }
    return lo == q->count ? lo - 1 : lo;
}

static size_t findBucket(Cube *q, Plane *p, const void *key) {
    size_t lo = 0, hi = p->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (sortCompareValues(q->ctx, bucketMax(q, p->buckets[mid]), key) <= 0)
            lo = mid + 1;
        else hi = mid;
    }
    return lo == p->count ? lo - 1 : lo;
}

static size_t upperBound(Cube *q, Bucket *b, const void *key) {
    size_t lo = 0, hi = b->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (sortCompareValues(q->ctx, recordAt(q, b, mid), key) <= 0)
            lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

static void growRoot(Cube *q) {
    size_t newcap = q->capacity * 2;
    Plane **newplanes = sortAlloc(q->ctx, newcap, sizeof *newplanes);
    memcpy(newplanes, q->planes, q->count * sizeof *newplanes);
    sortFree(q->ctx, q->planes, q->capacity, sizeof *q->planes);
    q->planes = newplanes;
    q->capacity = newcap;
}

static void splitPlane(Cube *q, size_t pi) {
    Plane *left = q->planes[pi];
    Plane *right = newPlane(q);
    size_t cut = left->count / 2;
    right->count = left->count - cut;
    memcpy(right->buckets, left->buckets + cut,
           right->count * sizeof *right->buckets);
    left->count = cut;
    if (q->count == q->capacity) growRoot(q);
    memmove(q->planes + pi + 2, q->planes + pi + 1,
            (q->count - pi - 1) * sizeof *q->planes);
    q->planes[pi + 1] = right;
    ++q->count;
}

static void splitBucket(Cube *q, size_t pi, size_t bi) {
    Plane *p = q->planes[pi];
    Bucket *left = p->buckets[bi];
    Bucket *right = newBucket(q);
    size_t cut = left->count / 2;
    right->count = left->count - cut;
    for (size_t i = 0; i < right->count; ++i)
        sortMove(q->ctx, recordAt(q, right, i), recordAt(q, left, cut + i));
    left->count = cut;
    memmove(p->buckets + bi + 2, p->buckets + bi + 1,
            (p->count - bi - 1) * sizeof *p->buckets);
    p->buckets[bi + 1] = right;
    if (++p->count > q->cap) splitPlane(q, pi);
}

static void insert(Cube *q, const void *key, int first) {
    size_t pi = first ? 0 : findPlane(q, key);
    Plane *p = q->planes[pi];
    size_t bi = first ? 0 : findBucket(q, p, key);
    Bucket *b = p->buckets[bi];
    size_t pos = upperBound(q, b, key);
    for (size_t j = b->count; j > pos; --j)
        sortMove(q->ctx, recordAt(q, b, j), recordAt(q, b, j - 1));
    sortMove(q->ctx, recordAt(q, b, pos), key);
    if (++b->count > q->cap) splitBucket(q, pi, bi);
}

void cubeSort(void *base, size_t n, size_t size, SortCompare cmp, SortStats *stats) {
    SortCtx c;
    if (!sortBegin(&c, base, n, size, cmp, stats)) return;

    size_t cap = 8;
    while ((long double)cap * cap * cap < (long double)n) cap *= 2;
    Cube q = {.ctx = &c, .cap = cap, .count = 1, .capacity = cap};
    q.planes = sortAlloc(&c, q.capacity, sizeof *q.planes);
    q.planes[0] = newPlane(&q);
    q.planes[0]->buckets[0] = newBucket(&q);
    q.planes[0]->count = 1;

    /* Do not overwrite the input until every record is in the cube. */
    for (size_t i = 0; i < n; ++i) insert(&q, sortElemAt(&c, i), i == 0);

    /* Each axis is ordered, so flattening does not need another sort. */
    size_t out = 0;
    for (size_t pi = 0; pi < q.count; ++pi) {
        Plane *p = q.planes[pi];
        for (size_t bi = 0; bi < p->count; ++bi) {
            Bucket *b = p->buckets[bi];
            for (size_t i = 0; i < b->count; ++i)
                sortMove(&c, sortElemAt(&c, out++), recordAt(&q, b, i));
            sortFree(&c, b->data, cap + 1, size);
            sortFree(&c, b, 1, sizeof *b);
        }
        sortFree(&c, p->buckets, cap + 1, sizeof *p->buckets);
        sortFree(&c, p, 1, sizeof *p);
    }
    assert(out == n);
    sortFree(&c, q.planes, q.capacity, sizeof *q.planes);
    sortEnd(&c);
}
