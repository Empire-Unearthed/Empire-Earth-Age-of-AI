// FLOOR AND CEIL WITHOUT THE LIBRARY: its floorf and ceilf (the target has SSE2, not SSE4.1's roundss) switch the x87's
// rounding mode there and back with two fldcw at each call - a fully zoomed-out paused frame of 3000 units spent 19 %
// of the render thread in them (the shadows' rows widened toward the sun, render_shadows.c shr_hook_rows: ~10^5 calls a
// frame). Here by the conversion toward zero, one step down (up) when that passed x; the same results to the bit -
// the sign of a zero too (floorf(-0.0) and ceilf(-0.5) are -0), whole numbers past 2^23, infinities and NaN as given.
internal inline float floor_exact(float x) {
    if (!(fabsf(x) < 8388608.0f)) return x;
    float t = (float)(int32_t)x;
    if (t > x) t -= 1.0f;
    return t == 0.0f ? copysignf(0.0f, x) : t;
}
internal inline float ceil_exact(float x) {
    if (!(fabsf(x) < 8388608.0f)) return x;
    float t = (float)(int32_t)x;
    if (t < x) t += 1.0f;
    return t == 0.0f ? copysignf(0.0f, x) : t;
}
#define floorf(x) floor_exact(x)
#define ceilf(x) ceil_exact(x)

// COMMON SMALL TOOLS (scripts/build/dup_check.py: one of each)
// qsort / bsearch over an array of pointers: by address
internal int ptr_cmp(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)*(void *const *)a, y = (uintptr_t)*(void *const *)b;
    return x < y ? -1 : x > y;
}
// a union-find's root of a (up[] its parents), the path halved on the way
internal int uf_find(int *up, int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; }
// the largest difference of n floats a[] from b[], relative to b where b is above 1
internal float floats_off(const float *a, const float *b, int n) {
    float w = 0.0f;
    for (int i = 0; i < n; i++) w = fmaxf(w, fabsf(a[i] - b[i]) / fmaxf(1.0f, fabsf(b[i])));
    return w;
}
// the performance counter's ticks (QueryPerformanceFrequency a second)
internal LONGLONG qpc_ticks(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
// x held to 0..1
internal inline float clamp01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

// log2 with the same bits on every PC (lockstep multiplayer: every PC must decide alike) - no library call, whose
// result can differ by a bit between CPUs
internal float det_log2f(float x) {
    if (!(x > 0)) return -1000.0f;
    union { float f; uint32_t u; } b = { x };
    int e = (int)((b.u >> 23) & 0xFF) - 127;
    b.u = (b.u & 0x007FFFFF) | 0x3F800000;
    float t = (b.f - 1.0f) / (b.f + 1.0f), t2 = t * t;
    return (float)e + 2.0f * t * (1.0f + t2 * (1.0f / 3 + t2 * (1.0f / 5 + t2 * (1.0f / 7)))) * 1.44269504f;
}
