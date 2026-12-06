// THE SIMULATION'S MATH: sine, cosine, tangent, their inverses, exp, log and pow with the same bits on every PC. The
// AI runs on every PC of a multiplayer game, so what it computes is the game: a library's sinf or powf is one more
// bit off on another library (MSVC's, glibc's, Apple's give different last bits) and two PCs part. OpenEE64's
// builds (EE_MOD_NATIVE: Windows, Linux, macOS alike) take the det_ functions below - only + - * /, comparisons,
// integer operations and sqrt (exact on every CPU), each in IEEE double and rounded once to the float asked for,
// under OpenEE64's float model (-ffp-contract=off: no fused multiply-add) - and the retail DLL keeps the C library's,
// so its machine code is what it was. A call site writes sim_sinf(x), sim_atan2f(y, x), sim_pow(x, y) ...
// Accuracy: a float within an ulp or two of the true value; a double within a few ulps, pow's within |y log2 x|
// times 2^-52. The coefficients are the Taylor series' own, written out as the doubles nearest to them.
// (base/math.c det_log2f is older and coarser, the text language's log2: its results stay as they are.)

#ifdef EE_MOD_NATIVE

typedef union { double d; uint64_t u; } det_bits;
internal inline double det_from_bits(uint64_t u) { det_bits b; b.u = u; return b.d; }
internal inline uint64_t det_to_bits(double d) { det_bits b; b.d = d; return b.u; }
// the quiet NaN of an undefined result, one bit pattern everywhere (x86's own default NaN has the sign set, ARM's not)
internal inline double det_nan(void) { return det_from_bits(0x7FF8000000000000ull); }
internal inline double det_inf(void) { return det_from_bits(0x7FF0000000000000ull); }
internal inline int det_is_nan(double x) { return (det_to_bits(x) & 0x7FFFFFFFFFFFFFFFull) > 0x7FF0000000000000ull; }
internal inline double det_abs(double x) { return det_from_bits(det_to_bits(x) & 0x7FFFFFFFFFFFFFFFull); }
internal inline int det_sign(double x) { return (int)(det_to_bits(x) >> 63); }   // 1: the sign bit set (-0 too)
// x * 2^n, rounded once: two steps where 2^n alone is no normal double
internal inline double det_ldexp(double x, int n) {
    if (n > 1023) { x *= 0x1p1023; n -= 1023; if (n > 1023) n = 1023; }
    if (n < -1022) { x *= 0x1p-969; n += 969; if (n < -1022) n = -1022; }
    return x * det_from_bits((uint64_t)(n + 1023) << 52);
}
// the whole number nearest x (|x| below 2^62; halves away from zero)
internal inline int64_t det_round(double x) { return (int64_t)(x < 0 ? x - 0.5 : x + 0.5); }

// THE QUADRANT: x = q pi/2 + r, |r| about pi/4 at most, q's two low bits returned. Large or double arguments by the
// bits of 2/pi (Payne and Hanek's way: the argument's 53-bit integer times a 192-bit window of 2/pi's bits from its
// exponent on, in 32-bit pieces - the product's two bits above the window's point the quadrant, those below the
// fraction); a float argument below 2^19 by pi/2 in three 33-bit parts, each product exact.
// The bits of 2/pi after the binary point, two zero words before them (a small argument's window starts there).
internal const uint32_t k_det_2opi[40] = {
    0, 0, 0xA2F9836E, 0x4E441529, 0xFC2757D1, 0xF534DDC0, 0xDB629599, 0x3C439041, 0xFE5163AB, 0xDEBBC561,
    0xB7246E3A, 0x424DD2E0, 0x06492EEA, 0x09D1921C, 0xFE1DEB1C, 0xB129A73E, 0xE88235F5, 0x2EBB4484, 0xE99C7026,
    0xB45F7E41, 0x3991D639, 0x835339F4, 0x9C845F8B, 0xBDF9283B, 0x1FF897FF, 0xDE05980F, 0xEF2F118B, 0x5A0A6D1F,
    0x6D367ECF, 0x27CB09B7, 0x4F463F66, 0x9E5FEA2D, 0x7527BAC7, 0xEBE5F17B, 0x3D0739F7, 0x8A5292EA, 0x6BFB5FB1,
    0x1F8D5D08, 0x56033046, 0xFC7B6BAB
};
#define DET_PIO2_HI 1.5707963267948966
#define DET_PIO2_LO 6.123233995736766e-17
#define DET_PIO4_HI 0.7853981633974483
#define DET_PIO4_LO 3.061616997868383e-17
#define DET_PI_HI 3.141592653589793
#define DET_PI_LO 1.2246467991473532e-16
// 32 bits of 2/pi from bit `at` on (1: the first after the point; 0 and below are zeros)
internal inline uint32_t det_2opi_bits(int at) {
    int i = at - 1 + 64, w = i >> 5, sh = i & 31;
    return sh ? (k_det_2opi[w] << sh) | (k_det_2opi[w + 1] >> (32 - sh)) : k_det_2opi[w];
}
// x finite, |x| above pi/4
internal inline int det_rem_pio2(double x, double *r) {
    uint64_t b = det_to_bits(x);
    int e = (int)((b >> 52) & 0x7FF);
    uint64_t m = (b & 0x000FFFFFFFFFFFFFull) | 0x0010000000000000ull;   // |x| = m 2^s
    int s = e - 1075, j0 = s - 1;   // the window from bit s - 1: the bits before it give multiples of 4
    uint32_t a[2] = { (uint32_t)m, (uint32_t)(m >> 32) }, v[6], p[8];
    for (int k = 0; k < 6; k++) v[5 - k] = det_2opi_bits(j0 + 32 * k);   // v[0] the window's lowest word
    for (int k = 0; k < 8; k++) p[k] = 0;
    for (int i = 0; i < 6; i++) {
        uint64_t carry = 0;
        for (int j = 0; j < 2; j++) {
            uint64_t t = (uint64_t)v[i] * a[j] + p[i + j] + carry;
            p[i + j] = (uint32_t)t;
            carry = t >> 32;
        }
        p[i + 2] = (uint32_t)carry;
    }
    // |x| 2/pi mod 4 = p / 2^190: the quadrant bits 190 and 191, the fraction's top 128 bits below them
    int q = (int)(p[5] >> 30);
    uint64_t hi = ((uint64_t)(p[5] & 0x3FFFFFFFu) << 34) | ((uint64_t)p[4] << 2) | (p[3] >> 30);
    uint64_t lo = ((uint64_t)(p[3] & 0x3FFFFFFFu) << 34) | ((uint64_t)p[2] << 2) | (p[1] >> 30);
    int neg = 0;
    if (hi >> 63) {   // half a quadrant or more: the next one, from below
        q++;
        neg = 1;
        lo = ~lo + 1;
        hi = ~hi + (lo == 0);
    }
    int shift = 0;
    if (!hi) { hi = lo; lo = 0; shift = 64; }
    if (!hi) { *r = 0; return (det_sign(x) ? -q : q) & 3; }
    int lz = __builtin_clzll(hi);
    if (lz) { hi = (hi << lz) | (lo >> (64 - lz)); shift += lz; }
    // the fraction = hi 2^-(128 + shift - 64); its top 62 bits as a positive whole number, converted once
    double f = det_ldexp((double)(int64_t)(hi >> 2), -62 - shift);
    double y = f * DET_PIO2_HI + f * DET_PIO2_LO;
    if (neg) y = -y;
    if (det_sign(x)) { y = -y; q = -q; }
    *r = y;
    return q & 3;
}
internal inline int det_rem_pio2f(float xf, double *r) {
    double x = xf, ax = det_abs(x);
    if (ax <= DET_PIO4_HI) { *r = x; return 0; }
    if (ax >= 524288.0) return det_rem_pio2(x, r);
    // k pi/2 taken off in parts of 33 bits: k below 2^20, so each k part is exact, and so is x - k P1 (both are
    // multiples of 2^-32 below 1 apart)
    int64_t k = det_round(ax * 0.6366197723675814);
    double kd = (double)k;
    double y = ((ax - kd * 1.5707963267341256) - kd * 6.077100506303966e-11) - kd * 2.0222662487111665e-21;
    if (det_sign(x)) { y = -y; k = -k; }
    *r = y;
    return (int)(k & 3);
}

// the kernels on |r| up to a little over pi/4: Taylor's series to the term below a double's last bit
internal inline double det_sin_k(double r) {
    if (det_abs(r) < 0x1p-27) return r;   // r itself (and -0 keeps its sign)
    double z = r * r;
    return r + r * z * (-0.16666666666666666 + z * (0.008333333333333333 + z * (-0.0001984126984126984
        + z * (2.7557319223985893e-06 + z * (-2.505210838544172e-08 + z * (1.6059043836821613e-10
        + z * (-7.647163731819816e-13 + z * 2.8114572543455206e-15)))))));
}
internal inline double det_cos_k(double r) {
    double z = r * r, hz = 0.5 * z, w = 1.0 - hz;
    double p = z * z * (0.041666666666666664 + z * (-0.001388888888888889 + z * (2.48015873015873e-05
        + z * (-2.755731922398589e-07 + z * (2.08767569878681e-09 + z * (-1.1470745597729725e-11
        + z * (4.779477332387385e-14 + z * -1.5619206968586225e-16)))))));
    return w + (((1.0 - w) - hz) + p);   // 1 - z/2 without losing the bits 1 - w rounded off
}
// sine (want 0), cosine (1) or tangent (2) of r in quadrant q
internal inline double det_trig_q(int q, double r, int want) {
    if (want == 2) return q & 1 ? -det_cos_k(r) / det_sin_k(r) : det_sin_k(r) / det_cos_k(r);
    q = (q + want) & 3;
    double v = q & 1 ? det_cos_k(r) : det_sin_k(r);
    return q & 2 ? -v : v;
}
internal inline double det_trig(double x, int want) {
    if (det_is_nan(x)) return x;
    if (det_abs(x) == det_inf()) return det_nan();
    double r = x;
    int q = det_abs(x) <= DET_PIO4_HI ? 0 : det_rem_pio2(x, &r);
    return det_trig_q(q, r, want);
}
internal inline float det_trigf(float x, int want) {
    if (det_is_nan(x)) return x;
    if (det_abs(x) == det_inf()) return (float)det_nan();
    double r;
    int q = det_rem_pio2f(x, &r);
    return (float)det_trig_q(q, r, want);
}
internal inline double det_sin(double x) { return det_trig(x, 0); }
internal inline double det_cos(double x) { return det_trig(x, 1); }
internal inline double det_tan(double x) { return det_trig(x, 2); }
internal inline float det_sinf(float x) { return det_trigf(x, 0); }
internal inline float det_cosf(float x) { return det_trigf(x, 1); }
internal inline float det_tanf(float x) { return det_trigf(x, 2); }

// ARCTANGENT: of |t| up to tan(pi/8), the angle halved once (t / (1 + sqrt(1 + t^2)), at most 0.199) and the series
// of that; of t up to 1, pi/4 + atan((t - 1) / (t + 1)) above tan(pi/8); above 1, pi/2 - atan(1/t)
internal inline double det_atan_k(double t) {
    if (det_abs(t) < 0x1p-27) return t;
    double u = t / (1.0 + sqrt(1.0 + t * t)), z = u * u;
    return 2.0 * (u + u * z * (-0.3333333333333333 + z * (0.2 + z * (-0.14285714285714285 + z * (0.1111111111111111
        + z * (-0.09090909090909091 + z * (0.07692307692307693 + z * (-0.06666666666666667 + z * (0.058823529411764705
        + z * (-0.05263157894736842 + z * (0.047619047619047616 + z * (-0.043478260869565216 + z * 0.04))))))))))));
}
internal inline double det_atan_01(double t) {   // 0 <= t <= 1
    if (t <= 0.41421356237309503) return det_atan_k(t);
    return DET_PIO4_HI + (det_atan_k((t - 1.0) / (t + 1.0)) + DET_PIO4_LO);
}
internal inline double det_atan(double x) {
    if (det_is_nan(x)) return x;
    double a = det_abs(x);
    double r = a <= 1.0 ? det_atan_01(a) : DET_PIO2_HI - (det_atan_01(1.0 / a) - DET_PIO2_LO);
    return det_sign(x) ? -r : r;
}
// atan2 with C99's cases: the signs of zeros and infinities say the quadrant
internal inline double det_atan2(double y, double x) {
    if (det_is_nan(x)) return x;
    if (det_is_nan(y)) return y;
    double ax = det_abs(x), ay = det_abs(y), a;
    if (ay == 0.0) a = det_sign(x) ? DET_PI_HI : 0.0;
    else if (ax == 0.0) a = DET_PIO2_HI;
    else if (ay == det_inf()) a = ax == det_inf() ? (det_sign(x) ? 3 * DET_PIO4_HI : DET_PIO4_HI) : DET_PIO2_HI;
    else if (ax == det_inf()) a = det_sign(x) ? DET_PI_HI : 0.0;
    else {
        a = ay <= ax ? det_atan_01(ay / ax) : DET_PIO2_HI - (det_atan_01(ax / ay) - DET_PIO2_LO);
        if (det_sign(x)) a = DET_PI_HI - (a - DET_PI_LO);
    }
    return det_sign(y) ? -a : a;
}
internal inline double det_asin(double x) {
    if (det_is_nan(x)) return x;
    double a = det_abs(x);
    if (a > 1.0) return det_nan();
    if (a < 0x1p-27) return x;
    double r = det_atan(a / sqrt((1.0 - a) * (1.0 + a)));   // a = 1: atan(inf), pi/2
    return det_sign(x) ? -r : r;
}
internal inline double det_acos(double x) {
    if (det_is_nan(x)) return x;
    if (det_abs(x) > 1.0) return det_nan();
    if (x == -1.0) return DET_PI_HI;
    return 2.0 * det_atan(sqrt((1.0 - x) / (1.0 + x)));
}
internal inline float det_atanf(float x) { return (float)det_atan(x); }
internal inline float det_atan2f(float y, float x) { return (float)det_atan2(y, x); }
internal inline float det_asinf(float x) { return (float)det_asin(x); }
internal inline float det_acosf(float x) { return (float)det_acos(x); }

// EXP AND LOG: e^r and 2^f by the series on |r| up to ln2/2, the power of two put into the exponent; ln of the
// mantissa m in [sqrt(2)/2, sqrt(2)) as 2 atanh(s), s = (m - 1)/(m + 1), written as f - s (f - R) (f = m - 1 exact)
#define DET_LN2_HI 0.6931471803691238      // ln 2's first 32 bits: k ln2_hi exact for every k an exponent takes
#define DET_LN2_LO 1.9082149292705877e-10
#define DET_INV_LN2 1.4426950408889634
internal inline double det_exp_k(double r) {   // e^r, |r| <= 0.35
    return 1.0 + r * (1.0 + r * (0.5 + r * (0.16666666666666666 + r * (0.041666666666666664
        + r * (0.008333333333333333 + r * (0.001388888888888889 + r * (0.0001984126984126984
        + r * (2.48015873015873e-05 + r * (2.7557319223985893e-06 + r * (2.755731922398589e-07
        + r * (2.505210838544172e-08 + r * (2.08767569878681e-09 + r * 1.6059043836821613e-10))))))))))));
}
internal inline double det_exp(double x) {
    if (det_is_nan(x)) return x;
    if (x > 709.782712893384) return det_inf();
    if (x < -745.1332191019412) return 0.0;
    int k = (int)det_round(x * DET_INV_LN2);
    double r = (x - k * DET_LN2_HI) - k * DET_LN2_LO;
    return det_ldexp(det_exp_k(r), k);
}
internal inline double det_exp2(double x) {
    if (det_is_nan(x)) return x;
    if (x >= 1024.0) return det_inf();
    if (x < -1080.0) return 0.0;
    int k = (int)det_round(x);
    return det_ldexp(det_exp_k((x - k) * 0.6931471805599453), k);   // x - k exact
}
// ln x as e ln2 + ln(1 + f): e the exponent, f the mantissa less 1; -1: x was no positive number (*ln its result)
internal inline int det_log_parts(double x, int *e, double *f) {
    if (det_is_nan(x)) { *f = x; return -1; }
    if (x < 0.0) { *f = det_nan(); return -1; }
    if (x == 0.0) { *f = -det_inf(); return -1; }
    if (x == det_inf()) { *f = x; return -1; }
    int adj = 0;
    if (x < 0x1p-1022) { x *= 0x1p54; adj = 54; }
    uint64_t b = det_to_bits(x);
    *e = (int)((b >> 52) & 0x7FF) - 1023 - adj;
    double m = det_from_bits((b & 0x000FFFFFFFFFFFFFull) | 0x3FF0000000000000ull);
    if (m > 1.4142135623730951) { m *= 0.5; ++*e; }
    *f = m - 1.0;
    return 0;
}
internal inline double det_log1p_k(double f) {   // ln(1 + f), |f| up to sqrt(2) - 1
    double s = f / (2.0 + f), z = s * s;
    double R = z * (0.6666666666666666 + z * (0.4 + z * (0.2857142857142857 + z * (0.2222222222222222
        + z * (0.18181818181818182 + z * (0.15384615384615385 + z * (0.13333333333333333 + z * (0.11764705882352941
        + z * (0.10526315789473684 + z * (0.09523809523809523 + z * 0.08695652173913043))))))))));
    return f - s * (f - R);
}
internal inline double det_log(double x) {
    int e = 0;
    double f;
    if (det_log_parts(x, &e, &f)) return f;
    return e * DET_LN2_HI + (det_log1p_k(f) + e * DET_LN2_LO);
}
internal inline double det_log2(double x) {
    int e = 0;
    double f;
    if (det_log_parts(x, &e, &f)) return f;   // a NaN or an infinity: log2's as ln's
    return e + det_log1p_k(f) * DET_INV_LN2;
}
// pow with C99's cases (x^0 and 1^y are 1 even of a NaN; a negative x takes a whole y only; zeros and infinities by
// their signs), else 2^(y log2 |x|), negative for a negative x and an odd y
internal inline double det_pow(double x, double y) {
    if (y == 0.0 || x == 1.0) return 1.0;
    if (det_is_nan(x)) return x;
    if (det_is_nan(y)) return y;
    double ax = det_abs(x), ay = det_abs(y);
    int odd = 0;
    if (det_sign(x)) {
        int whole = ay >= 0x1p53 || y == (double)(int64_t)y;
        if (whole && ay < 0x1p53) odd = (int)((int64_t)y & 1);
        if (!whole && ax != 0.0 && ax != det_inf()) return det_nan();
        if (x == -1.0 && ay == det_inf()) return 1.0;
    }
    double r = det_exp2(y * det_log2(ax));
    return odd ? -r : r;
}
internal inline float det_expf(float x) { return (float)det_exp(x); }
internal inline float det_exp2f(float x) { return (float)det_exp2(x); }
internal inline float det_logf(float x) { return (float)det_log(x); }
internal inline float det_powf(float x, float y) { return (float)det_pow(x, y); }

// CUBE ROOT: the exponent divided by 3, the mantissa's root from a line by four of Halley's steps (each triples the
// right digits: 10 % off -> 1e-3 -> 1e-9 -> below the last bit)
internal inline double det_cbrt(double x) {
    if (det_is_nan(x) || x == 0.0 || det_abs(x) == det_inf()) return x;
    double a = det_abs(x);
    int adj = 0;
    if (a < 0x1p-1022) { a *= 0x1p54; adj = 18; }
    uint64_t b = det_to_bits(a);
    int e = (int)((b >> 52) & 0x7FF) - 1023, q = e >= 0 ? e / 3 : -((2 - e) / 3), rr = e - 3 * q;
    double t = det_from_bits((b & 0x000FFFFFFFFFFFFFull) | ((uint64_t)(rr + 1023) << 52));   // in [1, 8)
    double g = 1.0 + (t - 1.0) * (1.0 / 7.0);
    for (int i = 0; i < 4; i++) {
        double g3 = g * g * g;
        g = g * (g3 + 2.0 * t) / (2.0 * g3 + t);
    }
    double r = det_ldexp(g, q - adj);
    return det_sign(x) ? -r : r;
}
internal inline float det_cbrtf(float x) { return (float)det_cbrt(x); }

// THE CALL SITES' NAMES: OpenEE64's builds the functions above, the retail DLL the C library's (its code unchanged)
#define sim_sinf(x) det_sinf(x)
#define sim_cosf(x) det_cosf(x)
#define sim_tanf(x) det_tanf(x)
#define sim_asinf(x) det_asinf(x)
#define sim_acosf(x) det_acosf(x)
#define sim_atanf(x) det_atanf(x)
#define sim_atan2f(y, x) det_atan2f(y, x)
#define sim_expf(x) det_expf(x)
#define sim_exp2f(x) det_exp2f(x)
#define sim_logf(x) det_logf(x)
#define sim_log2f(x) ((float)det_log2((float)(x)))
#define sim_powf(x, y) det_powf(x, y)
#define sim_cbrtf(x) det_cbrtf(x)
#define sim_sin(x) det_sin(x)
#define sim_cos(x) det_cos(x)
#define sim_tan(x) det_tan(x)
#define sim_asin(x) det_asin(x)
#define sim_acos(x) det_acos(x)
#define sim_atan(x) det_atan(x)
#define sim_atan2(y, x) det_atan2(y, x)
#define sim_exp(x) det_exp(x)
#define sim_exp2(x) det_exp2(x)
#define sim_log(x) det_log(x)
#define sim_log2(x) det_log2(x)
#define sim_pow(x, y) det_pow(x, y)
#define sim_cbrt(x) det_cbrt(x)

#else

#define sim_sinf(x) sinf(x)
#define sim_cosf(x) cosf(x)
#define sim_tanf(x) tanf(x)
#define sim_asinf(x) asinf(x)
#define sim_acosf(x) acosf(x)
#define sim_atanf(x) atanf(x)
#define sim_atan2f(y, x) atan2f(y, x)
#define sim_expf(x) expf(x)
#define sim_exp2f(x) exp2f(x)
#define sim_logf(x) logf(x)
#define sim_log2f(x) log2f(x)
#define sim_powf(x, y) powf(x, y)
#define sim_cbrtf(x) cbrtf(x)
#define sim_sin(x) sin(x)
#define sim_cos(x) cos(x)
#define sim_tan(x) tan(x)
#define sim_asin(x) asin(x)
#define sim_acos(x) acos(x)
#define sim_atan(x) atan(x)
#define sim_atan2(y, x) atan2(y, x)
#define sim_exp(x) exp(x)
#define sim_exp2(x) exp2(x)
#define sim_log(x) log(x)
#define sim_log2(x) log2(x)
#define sim_pow(x, y) pow(x, y)
#define sim_cbrt(x) cbrt(x)

#endif
