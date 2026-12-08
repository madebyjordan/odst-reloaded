// port/sdk/runtime/det_math.h: Cross-OS bit-exact deterministic math & qsort for Linux/Windows play.
#ifndef PORT_DET_MATH_H
#define PORT_DET_MATH_H

#include "port_abi.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (PORT_MS_ABI *port_det_qsort_cmp_t)(const void *, const void *);

void port_det_qsort(void *base, size_t nmemb, size_t size, port_det_qsort_cmp_t cmp);

double port_det_fabs(double x);
double port_det_floor(double x);
double port_det_ceil(double x);
double port_det_sqrt(double x);
double port_det_ldexp(double x, int exp);
double port_det_fmod(double x, double y);
double port_det_sin(double x);
double port_det_cos(double x);
double port_det_tan(double x);
double port_det_atan(double x);
double port_det_atan2(double y, double x);
double port_det_asin(double x);
double port_det_acos(double x);
double port_det_exp(double x);
double port_det_log(double x);
double port_det_log10(double x);
double port_det_pow(double x, double y);

float port_det_fabsf(float x);
float port_det_floorf(float x);
float port_det_ceilf(float x);
float port_det_sqrtf(float x);
float port_det_fmodf(float x, float y);
float port_det_sinf(float x);
float port_det_cosf(float x);
float port_det_tanf(float x);
float port_det_atanf(float x);
float port_det_atan2f(float y, float x);
float port_det_asinf(float x);
float port_det_acosf(float x);
float port_det_expf(float x);
float port_det_logf(float x);
float port_det_log10f(float x);
float port_det_powf(float x, float y);

#ifdef __cplusplus
}
#endif

#endif
