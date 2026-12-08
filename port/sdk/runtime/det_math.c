// port/sdk/runtime/det_math.c: Cross-OS bit-exact deterministic qsort and IEEE-754 libm.
// Compiled identically with -msse2 -mfpmath=sse -ffp-contract=off into BOTH Linux and Windows
// builds so synchronous co-op / Firefight simulations never diverge on glibc vs msvcrt/mingwex.

#include "det_math.h"

#include <stddef.h>
#include <stdint.h>

extern void *malloc(size_t size);
extern void free(void *ptr);

static inline void det_memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; ++i)
        d[i] = s[i];
}

// ============================================================================
// Deterministic stable mergesort (identical comparison sequence on all OSes)
// ============================================================================

static void det_insertion_sort(uint8_t *base, size_t n, size_t size,
                               port_det_qsort_cmp_t cmp, uint8_t *tmp)
{
    for (size_t i = 1; i < n; ++i) {
        uint8_t *cur = base + i * size;
        if (cmp(base + (i - 1) * size, cur) <= 0)
            continue;
        det_memcpy(tmp, cur, size);
        size_t j = i;
        while (j > 0 && cmp(base + (j - 1) * size, tmp) > 0) {
            det_memcpy(base + j * size, base + (j - 1) * size, size);
            --j;
        }
        det_memcpy(base + j * size, tmp, size);
    }
}

void port_det_qsort(void *base, size_t nmemb, size_t size, port_det_qsort_cmp_t cmp)
{
    if (!base || !cmp || nmemb < 2 || size == 0)
        return;

    uint8_t stack_buf[4096];
    uint8_t *buf = stack_buf;
    int heap_buf = 0;

    if (nmemb <= 16) {
        if (size > sizeof(stack_buf)) {
            buf = (uint8_t *)malloc(size);
            if (!buf)
                return;
            heap_buf = 1;
        }
        det_insertion_sort((uint8_t *)base, nmemb, size, cmp, buf);
        if (heap_buf)
            free(buf);
        return;
    }

    size_t total_bytes = nmemb * size;
    if (total_bytes > sizeof(stack_buf)) {
        buf = (uint8_t *)malloc(total_bytes);
        if (!buf) {
            // Fallback: deterministic stable insertion sort with single-element scratch.
            uint8_t *one = (size <= sizeof(stack_buf)) ? stack_buf : (uint8_t *)malloc(size);
            if (!one)
                return;
            det_insertion_sort((uint8_t *)base, nmemb, size, cmp, one);
            if (one != stack_buf)
                free(one);
            return;
        }
        heap_buf = 1;
    }

    uint8_t *src = (uint8_t *)base;
    uint8_t *dst = buf;

    // Pre-sort 8-element runs with stable insertion sort using dst[0..size) as temp.
    const size_t k_run = 8;
    for (size_t i = 0; i < nmemb; i += k_run) {
        size_t len = (nmemb - i < k_run) ? (nmemb - i) : k_run;
        det_insertion_sort(src + i * size, len, size, cmp, dst);
    }

    // Bottom-up stable mergesort across doubling run widths.
    for (size_t width = k_run; width < nmemb; width <<= 1) {
        for (size_t left = 0; left < nmemb; left += width << 1) {
            size_t mid = left + width;
            if (mid > nmemb)
                mid = nmemb;
            size_t right = left + (width << 1);
            if (right > nmemb)
                right = nmemb;

            size_t i = left, j = mid, k = left;
            while (i < mid && j < right) {
                if (cmp(src + i * size, src + j * size) <= 0) {
                    det_memcpy(dst + k * size, src + i * size, size);
                    ++i;
                } else {
                    det_memcpy(dst + k * size, src + j * size, size);
                    ++j;
                }
                ++k;
            }
            if (i < mid)
                det_memcpy(dst + k * size, src + i * size, (mid - i) * size);
            else if (j < right)
                det_memcpy(dst + k * size, src + j * size, (right - j) * size);
        }
        uint8_t *swap = src;
        src = dst;
        dst = swap;
    }

    if (src != (uint8_t *)base)
        det_memcpy(base, src, total_bytes);
    if (heap_buf)
        free(buf);
}

// ============================================================================
// IEEE-754 bit helpers
// ============================================================================

static inline uint64_t f64_to_u64(double x)
{
    union { double d; uint64_t u; } v;
    v.d = x;
    return v.u;
}

static inline double u64_to_f64(uint64_t u)
{
    union { double d; uint64_t u; } v;
    v.u = u;
    return v.d;
}

static inline uint32_t f32_to_u32(float x)
{
    union { float f; uint32_t u; } v;
    v.f = x;
    return v.u;
}

static inline float u32_to_f32(uint32_t u)
{
    union { float f; uint32_t u; } v;
    v.u = u;
    return v.f;
}

static inline double det_qnan(void) { return u64_to_f64(UINT64_C(0x7ff8000000000000)); }
static inline double det_inf(int neg)
{
    return u64_to_f64((neg ? UINT64_C(0x8000000000000000) : 0) | UINT64_C(0x7ff0000000000000));
}
static inline int det_isnan(double x)
{
    return (f64_to_u64(x) & UINT64_C(0x7fffffffffffffff)) > UINT64_C(0x7ff0000000000000);
}
static inline double det_copysign(double x, double y)
{
    return u64_to_f64((f64_to_u64(x) & UINT64_C(0x7fffffffffffffff)) |
                      (f64_to_u64(y) & UINT64_C(0x8000000000000000)));
}

// ============================================================================
// fabs / floor / ceil / sqrt / ldexp / fmod
// ============================================================================

double port_det_fabs(double x)
{
    return u64_to_f64(f64_to_u64(x) & UINT64_C(0x7fffffffffffffff));
}

float port_det_fabsf(float x)
{
    return u32_to_f32(f32_to_u32(x) & 0x7fffffffu);
}

static double det_round_f64(double x, int upward)
{
    uint64_t bits = f64_to_u64(x);
    uint64_t sign = bits & UINT64_C(0x8000000000000000);
    uint64_t mag = bits & UINT64_C(0x7fffffffffffffff);
    if (mag == 0 || mag >= UINT64_C(0x7ff0000000000000)) {
        if (mag > UINT64_C(0x7ff0000000000000))
            return det_qnan();
        return x;
    }
    unsigned int exp = (unsigned int)(mag >> 52);
    if (exp >= 1023u + 52u)
        return x;
    int away = ((sign == 0) == (upward != 0));
    if (exp < 1023u)
        return u64_to_f64(sign | (away ? UINT64_C(0x3ff0000000000000) : 0));
    uint64_t mask = (UINT64_C(1) << (1023u + 52u - exp)) - 1;
    return u64_to_f64((bits + (away ? mask : 0)) & ~mask);
}

static float det_round_f32(float x, int upward)
{
    uint32_t bits = f32_to_u32(x);
    uint32_t sign = bits & 0x80000000u;
    uint32_t mag = bits & 0x7fffffffu;
    if (mag == 0 || mag >= 0x7f800000u) {
        if (mag > 0x7f800000u)
            return u32_to_f32(0x7fc00000u);
        return x;
    }
    unsigned int exp = mag >> 23;
    if (exp >= 127u + 23u)
        return x;
    int away = ((sign == 0) == (upward != 0));
    if (exp < 127u)
        return u32_to_f32(sign | (away ? 0x3f800000u : 0));
    uint32_t mask = (1u << (127u + 23u - exp)) - 1;
    return u32_to_f32((bits + (away ? mask : 0)) & ~mask);
}

double port_det_floor(double x) { return det_round_f64(x, 0); }
double port_det_ceil(double x) { return det_round_f64(x, 1); }
float port_det_floorf(float x) { return det_round_f32(x, 0); }
float port_det_ceilf(float x) { return det_round_f32(x, 1); }

double port_det_sqrt(double x)
{
    uint64_t bits = f64_to_u64(x);
    uint64_t mag = bits & UINT64_C(0x7fffffffffffffff);
    if (mag > UINT64_C(0x7ff0000000000000) || (bits > UINT64_C(0x8000000000000000)))
        return det_qnan();
    double r;
    __asm__("sqrtsd %1, %0" : "=x"(r) : "x"(x));
    return r;
}

float port_det_sqrtf(float x)
{
    uint32_t bits = f32_to_u32(x);
    uint32_t mag = bits & 0x7fffffffu;
    if (mag > 0x7f800000u || bits > 0x80000000u)
        return u32_to_f32(0x7fc00000u);
    float r;
    __asm__("sqrtss %1, %0" : "=x"(r) : "x"(x));
    return r;
}

double port_det_ldexp(double x, int n)
{
    uint64_t u = f64_to_u64(x);
    uint64_t mag = u & UINT64_C(0x7fffffffffffffff);
    if (mag == 0 || mag >= UINT64_C(0x7ff0000000000000) || n == 0) {
        if (mag > UINT64_C(0x7ff0000000000000))
            return det_qnan();
        return x;
    }
    if (n > 1023) {
        x *= 0x1p1023;
        n -= 1023;
        if (n > 1023) {
            x *= 0x1p1023;
            n -= 1023;
            if (n > 1023)
                n = 1023;
        }
    } else if (n < -1022) {
        x *= 0x1p-1022 * 0x1p53;
        n += 1022 - 53;
        if (n < -1022) {
            x *= 0x1p-1022 * 0x1p53;
            n += 1022 - 53;
            if (n < -1022)
                n = -1022;
        }
    }
    double scale = u64_to_f64((uint64_t)(n + 1023) << 52);
    return x * scale;
}

double port_det_fmod(double x, double y)
{
    uint64_t ux = f64_to_u64(x);
    uint64_t uy = f64_to_u64(y);
    int ex = (int)((ux >> 52) & 0x7ff);
    int ey = (int)((uy >> 52) & 0x7ff);
    uint64_t sx = ux & UINT64_C(0x8000000000000000);

    if ((uy << 1) == 0 || ex == 0x7ff || (ey == 0x7ff && (uy << 12) != 0))
        return det_qnan();
    if ((ux << 1) <= (uy << 1)) {
        if ((ux << 1) == (uy << 1))
            return u64_to_f64(sx);
        return x;
    }

    uint64_t i;
    if (ex == 0) {
        for (i = ux << 12; (i >> 63) == 0; --ex, i <<= 1)
            ;
        ux <<= -ex + 1;
    } else {
        ux &= UINT64_C(0x000fffffffffffff);
        ux |= UINT64_C(0x0010000000000000);
    }
    if (ey == 0) {
        for (i = uy << 12; (i >> 63) == 0; --ey, i <<= 1)
            ;
        uy <<= -ey + 1;
    } else {
        uy &= UINT64_C(0x000fffffffffffff);
        uy |= UINT64_C(0x0010000000000000);
    }

    for (; ex > ey; --ex) {
        i = ux - uy;
        if ((i >> 63) == 0) {
            if (i == 0)
                return u64_to_f64(sx);
            ux = i;
        }
        ux <<= 1;
    }
    i = ux - uy;
    if ((i >> 63) == 0) {
        if (i == 0)
            return u64_to_f64(sx);
        ux = i;
    }
    while ((ux >> 52) == 0) {
        ux <<= 1;
        --ex;
    }

    if (ex > 0) {
        ux -= UINT64_C(0x0010000000000000);
        ux |= (uint64_t)ex << 52;
    } else {
        ux >>= -ex + 1;
    }
    return u64_to_f64(ux | sx);
}

// ============================================================================
// Trigonometric functions (FDLIBM Cody-Waite + minimax kernels)
// ============================================================================

static const double k_pi      = 3.14159265358979311600e+00; // 0x400921fb54442d18
static const double k_pi_lo   = 1.22464679914735320717e-16; // 0x3ca1a62633145c07
static const double k_pio2_hi = 1.57079632679489655800e+00; // 0x3ff921fb54442d18
static const double k_pio2_lo = 6.12323399573676603587e-17; // 0x3c91a62633145c07
static const double k_inv_pio2 = 6.36619772367581382433e-01;
static const double k_pio2_1   = 1.57079632673412561417e+00;
static const double k_pio2_2   = 6.07710050630396597660e-11;
static const double k_pio2_3   = 2.02226624871116645580e-21;
static const double k_pio2_3t  = 8.47842766036889956997e-32;

static double det_kernel_sin(double x, double y, int iy)
{
    static const double S1 = -1.66666666666666324348e-01;
    static const double S2 =  8.33333333332248946124e-03;
    static const double S3 = -1.98412698298579493134e-04;
    static const double S4 =  2.75573137070700676789e-06;
    static const double S5 = -2.50507602534068634195e-08;
    static const double S6 =  1.58969099521155010221e-10;
    double z = x * x;
    double v = z * x;
    double r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
    if (iy == 0)
        return x + v * (S1 + z * r);
    return x - ((z * (0.5 * y - v * r) - y) - v * S1);
}

static double det_kernel_cos(double x, double y)
{
    static const double C1 =  4.16666666666666019037e-02;
    static const double C2 = -1.38888888888741095749e-03;
    static const double C3 =  2.48015872894767294178e-05;
    static const double C4 = -2.75573143513906633035e-07;
    static const double C5 =  2.08757232129817482790e-09;
    static const double C6 = -1.13596475577881948265e-11;
    double z = x * x;
    double r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
    double hz = 0.5 * z;
    double w = 1.0 - hz;
    return w + (((1.0 - w) - hz) + (z * r - x * y));
}

// Reduce x modulo pi/2 into y[0] + y[1] in [-pi/4, pi/4], returning quadrant n mod 4.
static int det_rem_pio2(double x, double y[2])
{
    double ax = port_det_fabs(x);
    if (ax <= 0.785398163397448278999) { // pi/4
        y[0] = x;
        y[1] = 0.0;
        return 0;
    }

    // For huge |x|, fold modulo 2*pi first so integer quotient fits comfortably in int64_t.
    if (ax > 4194304.0) { // > 2^22
        static const double k_twopi = 6.28318530717958623200e+00;
        x = port_det_fmod(x, k_twopi);
    }

    double fn = det_round_f64(x * k_inv_pio2 + (x >= 0.0 ? 0.5 : -0.5), 0);
    // Floor(v + 0.5) for positive, ceil(v - 0.5) for negative -> nearest integer.
    if (x < 0.0)
        fn = det_round_f64(x * k_inv_pio2 - 0.5, 1);
    int64_t n = (int64_t)fn;

    double r = x - fn * k_pio2_1;
    double w = fn * k_pio2_2;
    y[0] = r - w;
    double err = (r - y[0]) - w;

    double r2 = y[0];
    double w2 = fn * k_pio2_3;
    y[0] = r2 - w2;
    err += (r2 - y[0]) - w2 - fn * k_pio2_3t;

    double hi = y[0] + err;
    y[1] = (y[0] - hi) + err;
    y[0] = hi;
    return (int)(n & 3);
}

double port_det_sin(double x)
{
    uint64_t mag = f64_to_u64(x) & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (mag < UINT64_C(0x3e40000000000000)) // |x| < 2^-27
        return x;
    if (mag <= UINT64_C(0x3fe921fb54442d18)) // |x| <= pi/4
        return det_kernel_sin(x, 0.0, 0);
    double y[2];
    int n = det_rem_pio2(x, y);
    switch (n & 3) {
    case 0: return  det_kernel_sin(y[0], y[1], 1);
    case 1: return  det_kernel_cos(y[0], y[1]);
    case 2: return -det_kernel_sin(y[0], y[1], 1);
    default: return -det_kernel_cos(y[0], y[1]);
    }
}

double port_det_cos(double x)
{
    uint64_t mag = f64_to_u64(x) & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (mag < UINT64_C(0x3e40000000000000)) // |x| < 2^-27
        return 1.0;
    if (mag <= UINT64_C(0x3fe921fb54442d18)) // |x| <= pi/4
        return det_kernel_cos(x, 0.0);
    double y[2];
    int n = det_rem_pio2(x, y);
    switch (n & 3) {
    case 0: return  det_kernel_cos(y[0], y[1]);
    case 1: return -det_kernel_sin(y[0], y[1], 1);
    case 2: return -det_kernel_cos(y[0], y[1]);
    default: return  det_kernel_sin(y[0], y[1], 1);
    }
}

double port_det_tan(double x)
{
    uint64_t mag = f64_to_u64(x) & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (mag < UINT64_C(0x3e40000000000000))
        return x;
    double y[2];
    int n = det_rem_pio2(x, y);
    double s = det_kernel_sin(y[0], y[1], 1);
    double c = det_kernel_cos(y[0], y[1]);
    return (n & 1) ? (-c / s) : (s / c);
}

// ============================================================================
// Inverse trigonometric functions (FDLIBM atan / atan2 / asin / acos)
// ============================================================================

double port_det_atan(double x)
{
    static const double atanhi[4] = {
        4.63647609000806093515e-01,
        7.85398163397448278999e-01,
        9.82793723247329054082e-01,
        1.57079632679489655800e+00,
    };
    static const double atanlo[4] = {
        2.26987774529616870924e-17,
        3.06161699786838301793e-17,
        1.39033110312309984516e-17,
        6.12323399573676603587e-17,
    };
    static const double aT[11] = {
         3.33333333333329318027e-01,
        -1.99999999998764832476e-01,
         1.42857142725034663711e-01,
        -1.11111104054623557880e-01,
         9.09088713343650656196e-02,
        -7.69187620504482999495e-02,
         6.66107313738753120669e-02,
        -5.83357013379057348645e-02,
         4.97687799461593236017e-02,
        -3.65315727442169155270e-02,
         1.62858201153657823623e-02,
    };

    uint64_t u = f64_to_u64(x);
    int neg = (u >> 63) != 0;
    uint64_t mag = u & UINT64_C(0x7fffffffffffffff);
    if (mag > UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (mag >= UINT64_C(0x4410000000000000)) // |x| >= 2^66 (includes +-inf)
        return neg ? -(atanhi[3] + atanlo[3]) : (atanhi[3] + atanlo[3]);

    double ax = u64_to_f64(mag);
    int id = -1;
    if (mag < UINT64_C(0x3fdc000000000000)) { // |x| < 7/16
        if (mag < UINT64_C(0x3e20000000000000)) // |x| < 2^-29
            return x;
        id = -1;
    } else {
        if (mag < UINT64_C(0x3ff3000000000000)) { // |x| < 19/16
            if (mag < UINT64_C(0x3fe6000000000000)) { // |x| < 11/16
                id = 0;
                ax = (2.0 * ax - 1.0) / (2.0 + ax);
            } else {
                id = 1;
                ax = (ax - 1.0) / (ax + 1.0);
            }
        } else {
            if (mag < UINT64_C(0x4003800000000000)) { // |x| < 39/16
                id = 2;
                ax = (ax - 1.5) / (1.0 + 1.5 * ax);
            } else {
                id = 3;
                ax = -1.0 / ax;
            }
        }
    }

    double z = ax * ax;
    double w = z * z;
    double s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] + w * aT[10])))));
    double s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
    double res;
    if (id < 0)
        res = ax - ax * (s1 + s2);
    else
        res = atanhi[id] - ((ax * (s1 + s2) - atanlo[id]) - ax);
    return neg ? -res : res;
}

double port_det_atan2(double y, double x)
{
    if (det_isnan(x) || det_isnan(y))
        return det_qnan();
    uint64_t ux = f64_to_u64(x);
    uint64_t uy = f64_to_u64(y);
    int xneg = (ux >> 63) != 0;
    int yneg = (uy >> 63) != 0;
    uint64_t mx = ux & UINT64_C(0x7fffffffffffffff);
    uint64_t my = uy & UINT64_C(0x7fffffffffffffff);

    if (ux == UINT64_C(0x3ff0000000000000)) // x == +1.0
        return port_det_atan(y);
    if (my == 0) {
        if (!xneg)
            return y;
        return yneg ? -k_pi : k_pi;
    }
    if (mx == 0)
        return yneg ? -k_pio2_hi : k_pio2_hi;
    if (mx == UINT64_C(0x7ff0000000000000)) {
        if (my == UINT64_C(0x7ff0000000000000)) {
            double v = xneg ? (3.0 * k_pio2_hi * 0.5) : (k_pio2_hi * 0.5);
            return yneg ? -v : v;
        }
        if (xneg)
            return yneg ? -k_pi : k_pi;
        return yneg ? -0.0 : 0.0;
    }
    if (my == UINT64_C(0x7ff0000000000000))
        return yneg ? -k_pio2_hi : k_pio2_hi;

    int ex = (int)(mx >> 52);
    int ey = (int)(my >> 52);
    double z;
    if (ey - ex > 60) {
        z = k_pio2_hi + 0.5 * k_pio2_lo;
    } else if (xneg && ey - ex < -60) {
        z = 0.0;
    } else {
        z = port_det_atan(port_det_fabs(y / x));
    }

    if (!xneg)
        return yneg ? -z : z;
    double r = k_pi - (z - k_pi_lo);
    return yneg ? -r : r;
}

double port_det_asin(double x)
{
    uint64_t u = f64_to_u64(x);
    uint64_t mag = u & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x3ff0000000000000)) { // |x| >= 1 or NaN
        if (mag == UINT64_C(0x3ff0000000000000))
            return det_copysign(k_pio2_hi + k_pio2_lo, x);
        return det_qnan();
    }
    if (mag < UINT64_C(0x3e40000000000000)) // |x| < 2^-27
        return x;
    double ax = u64_to_f64(mag);
    double s = port_det_sqrt((1.0 - ax) * (1.0 + ax));
    double r = (ax <= 0.7071067811865475)
        ? port_det_atan(ax / s)
        : (k_pio2_hi - (port_det_atan(s / ax) - k_pio2_lo));
    return (u >> 63) ? -r : r;
}

double port_det_acos(double x)
{
    uint64_t u = f64_to_u64(x);
    int neg = (u >> 63) != 0;
    uint64_t mag = u & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x3ff0000000000000)) { // |x| >= 1 or NaN
        if (mag == UINT64_C(0x3ff0000000000000))
            return neg ? (k_pi + k_pi_lo) : 0.0;
        return det_qnan();
    }
    if (mag < UINT64_C(0x3c60000000000000)) // |x| < 2^-57
        return k_pio2_hi + k_pio2_lo;
    return 2.0 * port_det_atan(port_det_sqrt((1.0 - x) / (1.0 + x)));
}

// ============================================================================
// Exponential & logarithmic functions (FDLIBM exp / log / log10 / pow)
// ============================================================================

static const double k_ln2_hi = 6.93147180369123816490e-01; // 0x3fe62e42fee00000
static const double k_ln2_lo = 1.90821492927058770002e-10; // 0x3dea39ef35793c76
static const double k_invln2 = 1.44269504088896338700e+00; // 0x3ff71547652b82fe

double port_det_exp(double x)
{
    static const double P1 =  1.66666666666666019037e-01;
    static const double P2 = -2.77777777770155933842e-03;
    static const double P3 =  6.61375632143793436117e-05;
    static const double P4 = -1.65339022054652515390e-06;
    static const double P5 =  4.13813679705723846039e-08;

    uint64_t u = f64_to_u64(x);
    int neg = (u >> 63) != 0;
    uint64_t mag = u & UINT64_C(0x7fffffffffffffff);
    if (mag >= UINT64_C(0x7ff0000000000000)) {
        if (mag > UINT64_C(0x7ff0000000000000))
            return det_qnan();
        return neg ? 0.0 : det_inf(0);
    }
    if (x > 7.09782712893383973096e+02)
        return det_inf(0);
    if (x < -7.45133219101941108420e+02)
        return 0.0;
    if (mag < UINT64_C(0x3e30000000000000)) // |x| < 2^-28
        return 1.0 + x;

    int k = 0;
    double hi = x, lo = 0.0;
    if (mag > UINT64_C(0x3fd62e42fefa39ef)) { // |x| > 0.5*ln2
        if (mag < UINT64_C(0x3ff0a2b23f3bab73)) { // |x| < 1.5*ln2
            k = neg ? -1 : 1;
            hi = neg ? (x + k_ln2_hi) : (x - k_ln2_hi);
            lo = neg ? -k_ln2_lo : k_ln2_lo;
        } else {
            k = (int)(k_invln2 * x + (neg ? -0.5 : 0.5));
            double t = (double)k;
            hi = x - t * k_ln2_hi;
            lo = t * k_ln2_lo;
        }
        x = hi - lo;
    }

    double t = x * x;
    double c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
    double y;
    if (k == 0)
        return 1.0 - ((x * c) / (c - 2.0) - x);
    y = 1.0 - ((lo - (x * c) / (2.0 - c)) - hi);
    return port_det_ldexp(y, k);
}

// Compute log(x) split as hi + lo for extra precision in log10 and pow.
static void det_log_hilo(double x, double *out_hi, double *out_lo)
{
    static const double Lg1 = 6.666666666666735130e-01;
    static const double Lg2 = 3.999999999940941908e-01;
    static const double Lg3 = 2.857142874366239149e-01;
    static const double Lg4 = 2.222219843214978396e-01;
    static const double Lg5 = 1.818357216161805012e-01;
    static const double Lg6 = 1.531383769920937332e-01;
    static const double Lg7 = 1.479819860511658591e-01;

    uint64_t u = f64_to_u64(x);
    int k = 0;
    if (u < UINT64_C(0x0010000000000000)) { // subnormal
        k -= 54;
        x *= 0x1p54;
        u = f64_to_u64(x);
    }
    k += (int)(u >> 52) - 1023;
    uint64_t mant = u & UINT64_C(0x000fffffffffffff);
    // Normalize into [sqrt(2)/2, sqrt(2)].
    if (mant >= UINT64_C(0x0006a09e667f3bcd)) { // >= sqrt(2) - 1
        ++k;
        u = mant | UINT64_C(0x3fe0000000000000); // [0.7071, 1.0)
    } else {
        u = mant | UINT64_C(0x3ff0000000000000); // [1.0, 1.4142)
    }
    double f = u64_to_f64(u) - 1.0;
    double hfsq = 0.5 * f * f;
    double s = f / (2.0 + f);
    double z = s * s;
    double w = z * z;
    double t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
    double t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
    double R = t2 + t1;
    double dk = (double)k;
    double hi = dk * k_ln2_hi + f;
    double err_hi = (dk * k_ln2_hi - hi) + f;
    double lo = err_hi + (s * (hfsq + R) - hfsq) + dk * k_ln2_lo;
    double sum = hi + lo;
    *out_hi = sum;
    *out_lo = (hi - sum) + lo;
}

double port_det_log(double x)
{
    uint64_t u = f64_to_u64(x);
    if ((u & UINT64_C(0x7fffffffffffffff)) == 0)
        return det_inf(1);
    if ((u >> 63) != 0 || u > UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (u == UINT64_C(0x7ff0000000000000))
        return x;
    if (u == UINT64_C(0x3ff0000000000000))
        return 0.0;
    double hi, lo;
    det_log_hilo(x, &hi, &lo);
    return hi + lo;
}

double port_det_log10(double x)
{
    static const double ivln10_hi = 4.34294481878168880939e-01; // 0x3fdbcb7b15200000
    static const double ivln10_lo = 2.50829467116452752298e-11; // 0x3dbb9438ca9aadd5
    uint64_t u = f64_to_u64(x);
    if ((u & UINT64_C(0x7fffffffffffffff)) == 0)
        return det_inf(1);
    if ((u >> 63) != 0 || u > UINT64_C(0x7ff0000000000000))
        return det_qnan();
    if (u == UINT64_C(0x7ff0000000000000))
        return x;
    if (u == UINT64_C(0x3ff0000000000000))
        return 0.0;
    double hi, lo;
    det_log_hilo(x, &hi, &lo);
    // Truncate hi to 26 bits for exact product with ivln10_hi.
    double hi_h = u64_to_f64(f64_to_u64(hi) & UINT64_C(0xfffffffff8000000));
    double hi_l = (hi - hi_h) + lo;
    return hi_h * ivln10_hi + (hi_h * ivln10_lo + hi_l * (ivln10_hi + ivln10_lo));
}

// Check if y is an integer: 0 = not integer, 1 = odd integer, 2 = even integer.
static int det_int_parity(double y)
{
    uint64_t u = f64_to_u64(y) & UINT64_C(0x7fffffffffffffff);
    int exp = (int)(u >> 52) - 1023;
    if (exp < 0)
        return 0;
    if (exp >= 53)
        return 2; // all doubles >= 2^53 are even integers
    uint64_t mant = (u & UINT64_C(0x000fffffffffffff)) | UINT64_C(0x0010000000000000);
    int shift = 52 - exp;
    uint64_t frac_mask = (UINT64_C(1) << shift) - 1;
    if ((mant & frac_mask) != 0)
        return 0;
    return ((mant >> shift) & 1) ? 1 : 2;
}

double port_det_pow(double x, double y)
{
    uint64_t ux = f64_to_u64(x);
    uint64_t uy = f64_to_u64(y);
    uint64_t mx = ux & UINT64_C(0x7fffffffffffffff);
    uint64_t my = uy & UINT64_C(0x7fffffffffffffff);
    int xneg = (ux >> 63) != 0;
    int yneg = (uy >> 63) != 0;

    if (my == 0)
        return 1.0;
    if (ux == UINT64_C(0x3ff0000000000000)) // x == +1.0
        return 1.0;
    if (det_isnan(x) || det_isnan(y))
        return det_qnan();

    int parity = det_int_parity(y);
    if (my == UINT64_C(0x7ff0000000000000)) { // y == +-inf
        if (mx == UINT64_C(0x3ff0000000000000)) // |x| == 1
            return 1.0;
        int gt1 = mx > UINT64_C(0x3ff0000000000000);
        return (gt1 != yneg) ? det_inf(0) : 0.0;
    }
    if (mx == UINT64_C(0x7ff0000000000000)) { // x == +-inf
        double r = yneg ? 0.0 : det_inf(0);
        return (xneg && parity == 1) ? -r : r;
    }
    if (mx == 0) { // x == +-0
        double r = yneg ? det_inf(0) : 0.0;
        return (xneg && parity == 1) ? -r : r;
    }

    double sign = 1.0;
    if (xneg) {
        if (parity == 0)
            return det_qnan();
        if (parity == 1)
            sign = -1.0;
        x = -x;
    }

    if (y == 1.0)
        return sign * x;
    if (y == 2.0)
        return x * x;
    if (y == 0.5)
        return sign * port_det_sqrt(x);
    if (y == -1.0)
        return sign / x;

    // High-precision y * log(x) using split hi/lo multiplication.
    double lhi, llo;
    det_log_hilo(x, &lhi, &llo);
    double yh = u64_to_f64(f64_to_u64(y) & UINT64_C(0xfffffffff8000000));
    double yl = y - yh;
    double lh = u64_to_f64(f64_to_u64(lhi) & UINT64_C(0xfffffffff8000000));
    double ll = (lhi - lh) + llo;

    double p_hi = yh * lh;
    double p_lo = yh * ll + yl * lhi + yl * llo;
    double t = p_hi + p_lo;

    if (t > 709.78271289338397)
        return sign * det_inf(0);
    if (t < -745.13321910194111)
        return sign * 0.0;

    // Split t into k*ln2 + r for accurate exp(p_hi + p_lo).
    int k = (int)(k_invln2 * t + (t >= 0.0 ? 0.5 : -0.5));
    double dk = (double)k;
    double r_hi = p_hi - dk * k_ln2_hi;
    double r_lo = p_lo - dk * k_ln2_lo;
    double r = r_hi + r_lo;

    static const double P1 =  1.66666666666666019037e-01;
    static const double P2 = -2.77777777770155933842e-03;
    static const double P3 =  6.61375632143793436117e-05;
    static const double P4 = -1.65339022054652515390e-06;
    static const double P5 =  4.13813679705723846039e-08;
    double r2 = r * r;
    double c = r - r2 * (P1 + r2 * (P2 + r2 * (P3 + r2 * (P4 + r2 * P5))));
    double z = 1.0 - (((-r_lo) - (r * c) / (2.0 - c)) - r_hi);
    return sign * port_det_ldexp(z, k);
}

// ============================================================================
// Float wrappers (matching Xbox math.h double-promoted precision, < 0.5 ULP)
// ============================================================================

float port_det_fmodf(float x, float y) { return (float)port_det_fmod((double)x, (double)y); }
float port_det_sinf(float x) { return (float)port_det_sin((double)x); }
float port_det_cosf(float x) { return (float)port_det_cos((double)x); }
float port_det_tanf(float x) { return (float)port_det_tan((double)x); }
float port_det_atanf(float x) { return (float)port_det_atan((double)x); }
float port_det_atan2f(float y, float x) { return (float)port_det_atan2((double)y, (double)x); }
float port_det_asinf(float x) { return (float)port_det_asin((double)x); }
float port_det_acosf(float x) { return (float)port_det_acos((double)x); }
float port_det_expf(float x) { return (float)port_det_exp((double)x); }
float port_det_logf(float x) { return (float)port_det_log((double)x); }
float port_det_log10f(float x) { return (float)port_det_log10((double)x); }
float port_det_powf(float x, float y) { return (float)port_det_pow((double)x, (double)y); }
