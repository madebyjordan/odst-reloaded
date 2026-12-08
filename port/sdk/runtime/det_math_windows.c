// port/sdk/runtime/det_math_windows.c: Bind Windows CRT qsort and libm symbols (and __imp_*
// import pointers for _CRTIMP declarations) to the cross-OS deterministic port_det_* functions
// so Windows and Linux compute bit-identical results in synchronous co-op / Firefight.

#include "det_math.h"

#include <stddef.h>

void __cdecl qsort(void *base, size_t nmemb, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    port_det_qsort(base, nmemb, size, cmp);
}

double __cdecl fabs(double x) { return port_det_fabs(x); }
double __cdecl floor(double x) { return port_det_floor(x); }
double __cdecl ceil(double x) { return port_det_ceil(x); }
double __cdecl sqrt(double x) { return port_det_sqrt(x); }
double __cdecl ldexp(double x, int exp) { return port_det_ldexp(x, exp); }
double __cdecl fmod(double x, double y) { return port_det_fmod(x, y); }
double __cdecl sin(double x) { return port_det_sin(x); }
double __cdecl cos(double x) { return port_det_cos(x); }
double __cdecl tan(double x) { return port_det_tan(x); }
double __cdecl atan(double x) { return port_det_atan(x); }
double __cdecl atan2(double y, double x) { return port_det_atan2(y, x); }
double __cdecl asin(double x) { return port_det_asin(x); }
double __cdecl acos(double x) { return port_det_acos(x); }
double __cdecl exp(double x) { return port_det_exp(x); }
double __cdecl log(double x) { return port_det_log(x); }
double __cdecl log10(double x) { return port_det_log10(x); }
double __cdecl pow(double x, double y) { return port_det_pow(x, y); }

float __cdecl fabsf(float x) { return port_det_fabsf(x); }
float __cdecl floorf(float x) { return port_det_floorf(x); }
float __cdecl ceilf(float x) { return port_det_ceilf(x); }
float __cdecl sqrtf(float x) { return port_det_sqrtf(x); }
float __cdecl fmodf(float x, float y) { return port_det_fmodf(x, y); }
float __cdecl sinf(float x) { return port_det_sinf(x); }
float __cdecl cosf(float x) { return port_det_cosf(x); }
float __cdecl tanf(float x) { return port_det_tanf(x); }
float __cdecl atanf(float x) { return port_det_atanf(x); }
float __cdecl atan2f(float y, float x) { return port_det_atan2f(y, x); }
float __cdecl asinf(float x) { return port_det_asinf(x); }
float __cdecl acosf(float x) { return port_det_acosf(x); }
float __cdecl expf(float x) { return port_det_expf(x); }
float __cdecl logf(float x) { return port_det_logf(x); }
float __cdecl log10f(float x) { return port_det_log10f(x); }
float __cdecl powf(float x, float y) { return port_det_powf(x, y); }

// _CRTIMP (dllimport) call sites reference __imp_<name>. Provide static import-pointer
// definitions ahead of libmsvcrt.a so lld-link resolves them locally with 0 msvcrt.dll imports.
void (__cdecl *const __imp_qsort)(void *, size_t, size_t, int (__cdecl *)(const void *, const void *)) = qsort;
double (__cdecl *const __imp_ldexp)(double, int) = ldexp;
double (__cdecl *const __imp_fabs)(double) = fabs;
double (__cdecl *const __imp_floor)(double) = floor;
double (__cdecl *const __imp_ceil)(double) = ceil;
double (__cdecl *const __imp_sqrt)(double) = sqrt;
double (__cdecl *const __imp_fmod)(double, double) = fmod;
double (__cdecl *const __imp_sin)(double) = sin;
double (__cdecl *const __imp_cos)(double) = cos;
double (__cdecl *const __imp_tan)(double) = tan;
double (__cdecl *const __imp_atan)(double) = atan;
double (__cdecl *const __imp_atan2)(double, double) = atan2;
double (__cdecl *const __imp_asin)(double) = asin;
double (__cdecl *const __imp_acos)(double) = acos;
double (__cdecl *const __imp_exp)(double) = exp;
double (__cdecl *const __imp_log)(double) = log;
double (__cdecl *const __imp_log10)(double) = log10;
double (__cdecl *const __imp_pow)(double, double) = pow;
