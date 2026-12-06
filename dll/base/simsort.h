// SORTING AND LOOKING UP, alike on every PC: qsort leaves the order of equal elements to the library (MSVC's,
// glibc's and Apple's each put them differently), and bsearch may land on any of several equal ones - where the AI
// sorts what it decides by, two PCs of a multiplayer game would part. OpenEE64's builds (EE_MOD_NATIVE: Windows,
// Linux, macOS alike) sort here, as OpenEE64's own code does (its docs/BUILD.md, "Floating point"): a stable merge
// sort - equal elements keep the order they had - and a binary search that finds the first of the equal ones. The
// retail DLL keeps the C library's qsort and bsearch, its code as it was. Same arguments as qsort and bsearch.

#ifdef EE_MOD_NATIVE

#define SIM_SORT_RUN 16   // runs of this many sorted by insertion first, then merged in pairs

internal inline void sim_sort_swap(char *a, char *b, size_t size) {
    for (size_t i = 0; i < size; i++) { char t = a[i]; a[i] = b[i]; b[i] = t; }
}
// insertion sort of n elements by swaps (stable: an element passes only greater ones)
internal inline void sim_sort_insert(char *a, size_t n, size_t size, int (*cmp)(const void *, const void *)) {
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0 && cmp(a + (j - 1) * size, a + j * size) > 0; j--)
            sim_sort_swap(a + (j - 1) * size, a + j * size, size);
}
// [lo, mid) and [mid, hi) of src, each sorted, merged into dst (the left one's first of equals)
internal inline void sim_sort_merge(const char *src, char *dst, size_t lo, size_t mid, size_t hi, size_t size,
                                    int (*cmp)(const void *, const void *)) {
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (cmp(src + j * size, src + i * size) < 0) memcpy(dst + k++ * size, src + j++ * size, size);
        else memcpy(dst + k++ * size, src + i++ * size, size);
    }
    if (i < mid) memcpy(dst + k * size, src + i * size, (mid - i) * size);
    else if (j < hi) memcpy(dst + k * size, src + j * size, (hi - j) * size);
}
internal inline void sim_sort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *)) {
    if (n < 2 || !size) return;
    char *a = (char *)base;
    for (size_t lo = 0; lo < n; lo += SIM_SORT_RUN)
        sim_sort_insert(a + lo * size, n - lo < SIM_SORT_RUN ? n - lo : SIM_SORT_RUN, size, cmp);
    if (n <= SIM_SORT_RUN) return;
    char *buf = n <= (size_t)-1 / size ? (char *)malloc(n * size) : NULL;
    if (!buf) { sim_sort_insert(a, n, size, cmp); return; }   // no memory: slower, the same order
    char *src = a, *dst = buf;
    for (size_t w = SIM_SORT_RUN; w < n; w *= 2) {
        for (size_t lo = 0; lo < n; lo += 2 * w) {
            size_t mid = lo + w < n ? lo + w : n, hi = lo + 2 * w < n ? lo + 2 * w : n;
            sim_sort_merge(src, dst, lo, mid, hi, size, cmp);
        }
        char *t = src; src = dst; dst = t;
    }
    if (src != a) memcpy(a, src, n * size);
    free(buf);
}
// the first of the elements that compare equal to key (cmp(key, element), as bsearch calls it), NULL: none
internal inline void *sim_bsearch(const void *key, const void *base, size_t n, size_t size,
                                  int (*cmp)(const void *, const void *)) {
    const char *a = (const char *)base;
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cmp(key, a + mid * size) > 0) lo = mid + 1;
        else hi = mid;
    }
    return lo < n && !cmp(key, a + lo * size) ? (void *)(a + lo * size) : NULL;
}

#else

#define sim_sort qsort
#define sim_bsearch bsearch

#endif
