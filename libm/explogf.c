//
// exp and log (hyperbolic CORDIC)
//
#include <math.h>
#include "cordic.h"

#define WORD(x) (*(unsigned int *)&(x))
#define LN2_HI  0x1.62e400p-1f
#define LN2_LO  0x1.7f7d1cp-20f
#define LOG10_2_HI 0x1.344000p-2f
#define LOG10_2_LO 0x1.3509f8p-18f
#define QONE    0x40000000UL       // 1.0 in Q30

//
// Cody-Waite range reduction
// exp(x) = exp(r) * 2^n, r = x - n * ln2
// exp2(x) = exp2(r) * 2^n, r = x - n
// exp10(x) = exp10(r) * 2^n, r = x - n * log10(2)
//
static unsigned long reduced_expf(float x, int *ep)
{
  static float fn;

  *ep = (int)(x * M_LOG2E + copysignf(0.5f, x));
  fn = (float)*ep;
  return __cordic_exp_q30((long)ldexpf((x - fn * LN2_HI) - fn * LN2_LO, 30));
}

float expf(float x)
{
  int n;
  static unsigned long q;

  if (isnan(x)) {
    return x;
  }
  // smallest float with exp(x) rounded to +Inf
  if (x >= 0x1.62e430p+6f) {
    return INFINITY;
  }
  if (x < -0x1.9fe368p+6f) {
    return 0;
  }
  q = reduced_expf(x, &n);
  return ldexpf((float)q, n - 30);
}

float exp2f(float x)
{
  int n;

  if (isnan(x)) {
    return x;
  }
  if (x >= 128.0f) {
    return INFINITY;
  }
  if (x < -150.0f) {
    return 0;
  }
  n = (int)(x + copysignf(0.5f, x));
  return ldexpf((float)__cordic_exp2_q30((long)ldexpf(x - (float)n, 30)), n - 30);
}

float exp10f(float x)
{
  int n;
  static float fn;

  if (isnan(x)) {
    return x;
  }
  if (x >= 38.531841f) {
    return INFINITY;
  }
  if (x < -0x1.693c6ap+5f) {
    return 0;
  }
  n = (int)(x * 0x1.a934f0p+1f + copysignf(0.5f, x));
  fn = (float)n;
  return ldexpf((float)__cordic_exp10_q31((long)ldexpf((x - fn * LOG10_2_HI) - fn * LOG10_2_LO, 31)), n - 30);
}

//
// expm1(x) = 2^n * (exp(r) - 2^-n)
// Subtract before Q30 -> float
//
float expm1f(float x)
{
  int n;
  static unsigned long q;

  if (isnan(x) || x == 0.0f) {
    return x;
  }
  if (x >= 0x1.62e430p+6f) {
    return INFINITY;
  }
  if (x <= -0x1.154246p+4f) {
    return -1.0f;
  }

  // Q30 loses relative accuracy near zero
  if (fabsf(x) < 0.125f) {
    return x + x * x * (0.5f + x * (0x1.555554p-3f + x * (0x1.555556p-5f +
           x * (0x1.111112p-7f + x * 0x1.6c16c2p-10f))));
  }

  q = reduced_expf(x, &n);
  if (n >= 31) {
    return ldexpf((float)q, n - 30);
  }
  if (n > 0) {
    return ldexpf((float)(q - (QONE >> n)), n - 30);
  }
  if (n == 0) {
    return ldexpf((float)((long)q - (long)QONE), -30);
  }
  return ldexpf((float)((long)(q >> -n) - (long)QONE), -30);
}

//
// sinh(a) = (exp(a) - exp(-a)) / 2, a = |x|
// t = expm1(a), sinh(a) = t - t*t/(2*(t+1))
//
float sinhf(float x)
{
  static float a;
  float t;
  static int n;
  static unsigned long q;

  if (!isfinite(x)) {
    return x;
  }
  a = fabsf(x);
  if (a >= 89.4159927f) {
    return copysignf(INFINITY, x);
  }
  if (a < 0x1p-11f) {
    return x;
  }
  if (a < 0.5f) {
    t = expm1f(a);
    return copysignf(t - 0.5f * (t * t / (t + 1.0f)), x);
  }
  // sinh(a) = (q - 2^(60-2*n)/q) * 2^(n-31)
  q = reduced_expf(a, &n);
  if (a <= 9.0f) {
    q -= (unsigned long)(0x1p60f / (float)q) >> (n * 2);
  }
  return copysignf(ldexpf((float)q, n - 31), x);
}

//
// h = exp(a) / 2, cosh(a) = h + 0.25/h
//
float coshf(float x)
{
  static float a;
  static int n;
  static unsigned long q;
  float h;

  a = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (a >= 89.4159927f) {
    return INFINITY;
  }
  if (a < 0x1p-12f) {
    return 1.0f;
  }
  q = reduced_expf(a, &n);
  h = ldexpf((float)q, n - 31);
  return a > 8.5f ? h : h + 0.25f/h;
}

//
// tanh(x) = sinh(x) / cosh(x)
// tanh(a) = (q - 2^(30-n)) / (q + 2^(30-n)), exp(2*a) = q * 2^(n-30)
//
float tanhf(float x)
{
  static float a;
  int n;
  unsigned long q;

  if (isnan(x)) {
    return x;
  }
  a = fabsf(x);
  if (a < 0x1p-12f) {
    return x;
  }
  // smallest positive float with tanh(a) rounded to 1
  if (a >= 0x1.205968p+3f) {
    return copysignf(1.0f, x);
  }
  if (a < 0.75f) {
    return __cordic_tanh_core(x);
  }
  q = reduced_expf(a + a, &n);
  return copysignf(__cordic_tanh_exp(q, n), x);
}

//
// x = m * 2^e, 0.75 <= m < 1.5 (ln), sqrt(0.5) <= m < sqrt(2) (log2, log10)
// log(m) = 2 * atanh((m-1)/(m+1))
// c: log1p rounding correction
//
static float logarithm(float x, unsigned char base, float c)
{
  int e;
  static float d;
  static float l;
  static float fe;

  if (x == 0.0f) {
    return -INFINITY;
  }
  if (signbit(x)) {
    return NAN;
  }
  if (!isfinite(x)) {
    return x;
  }
  x = frexpf(x, &e);
  if (WORD(x) < (base == 0 ? 0x3f40 : 0x3f35) ||
      (base != 0 && WORD(x) == 0x3f35 && *((unsigned int *)&x+1) < 0x04f4)) {
    WORD(x) += 0x0080;
    --e;
  }

  d = x - 1.0f;
  if (base == 2) {
    if (!WORD(d)) {  // d == 0
      return (float)e;
    }
    l = __cordic_log2_core(d);
    return e ? (float)e + l : l;
  }

  if (base == 10) {
    l = WORD(d) ? __cordic_log10_core(d) : 0.0f;
    if (!e) {
      return l;
    }
    fe = (float)e;
    return fe * LOG10_2_HI + (l + fe * LOG10_2_LO);
  }

  if ((WORD(d) & 0x7fff) < 0x3900) {
    l = d * (1.0f - 0.5f * d);
  } else {
    l = __cordic_log_core(d);
  }

  if (!e) {
    return l + c;
  }
  fe = (float)e;
  return fe * LN2_HI + (l + (fe * LN2_LO + c));
}

float logf(float x)
{
  return logarithm(x, 0, 0.0f);
}

float log2f(float x)
{
  return logarithm(x, 2, 0.0f);
}

float log10f(float x)
{
  return logarithm(x, 10, 0.0f);
}

float log1pf(float x)
{
  static float u;
  float c;

  if (isnan(x) || x == 0.0f) {
    return x;
  }
  if (x < -1.0f) {
    return NAN;
  }
  if (x == -1.0f) {
    return -INFINITY;
  }
  if (isinf(x)) {
    return INFINITY;
  }
  if (fabsf(x) < 0x1p-12f) {
    return x - 0.5f * x * x;
  }

  if (fabsf(x) < 0.5f) {
    return __cordic_log_core(x);
  }

  u = 1.0f + x;
  // c = rounding error of 1+x
  c = (x > 1.0f) ? 1.0f - (u - x) : x - (u - 1.0f);
  return logarithm(u, 0, c/u);
}
