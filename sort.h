typedef int (*SortCompare)(const void* a, const void* b);

typedef struct {
    size_t comparisons;
    size_t moves;
} SortStats;

void shellSort(
    void* base,
    size_t n,
    size_t size,
    SortCompare cmp,
    SortStats* stats
);

void quickSort(
    void* base,
    size_t n,
    size_t size,
    SortCompare cmp,
    SortStats* stats
);

void cubeSort(
    void* base,
    size_t n,
    size_t size,
    SortCompare cmp,
    SortStats* stats
);