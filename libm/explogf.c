//
// exp and log (hyperbolic CORDIC)
//
#include <math.h>
#include "cordic.h"

#define WORD(x) (*(unsigned int *)&(x))
#define LN2_HI  0x1.62e400p-1f
#define LN2_LO  0x1.7f7d1cp-20f
#define QONE    0x40000000UL       // 1.0 in Q30

//
// Cody-Waite range reduction
// exp(x) = exp(r) * 2^n, r = x - n * ln2
// exp2(x) = exp(r) * 2^n, r = (x - n) * ln2
// exp10(x) = exp(r) * 2^n, r = (x - n * log10(2)) * ln10
//
// exp(r) in Q30, n in static work area
//
static int n;

static unsigned long reduced_exp(float x, int base)
{
  float fn, r;

  if (base == 2) {
    n = (int)(x + copysignf(0.5f, x));
    r = (x - (float)n) * M_LN2;
  } else if (base == 10) {
    n = (int)(x * 0x1.a934f0p+1f + copysignf(0.5f, x));
    fn = (float)n;
    r = (x - fn * 0x1.344000p-2f) - fn * 0x1.3509f8p-18f;
    // r * ln10 = 2*r + r*(ln10-2)
    r = 2.0f * r + r * 0x1.35d8dep-2f;
  } else {
    n = (int)(x * M_LOG2E + copysignf(0.5f, x));
    fn = (float)n;
    r = (x - fn * LN2_HI) - fn * LN2_LO;
  }
  return __cordic_exp_q30((long)ldexpf(r, 30));
}

static float exp_scale(float x, int shift, int base)
{
  unsigned long q = reduced_exp(x, base);
  return ldexpf((float)q, n + shift - 30);
}

float expf(float x)
{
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
  return exp_scale(x, 0, 0);
}

float exp2f(float x)
{
  if (isnan(x)) {
    return x;
  }
  if (x >= 128.0f) {
    return INFINITY;
  }
  if (x < -150.0f) {
    return 0;
  }
  return exp_scale(x, 0, 2);
}

float exp10f(float x)
{
  if (isnan(x)) {
    return x;
  }
  if (x >= 38.531841f) {
    return INFINITY;
  }
  if (x < -0x1.693c6ap+5f) {
    return 0;
  }
  return exp_scale(x, 0, 10);
}

//
// expm1(x) = 2^n * (exp(r) - 2^-n)
// Subtract before Q30 -> float
//
float expm1f(float x)
{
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

  unsigned long q = reduced_exp(x, 0);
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
// t = expm1(a), sinh(a) = (t + t/(t+1)) / 2
//
float sinhf(float x)
{
  float a = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (a >= 89.4159927f) {
    return copysignf(INFINITY, x);
  }
  if (a < 0x1p-11f) {
    return x;
  }
  if (a < 0.5f) {
    float t = expm1f(a);
    return copysignf((t + t / (t + 1.0f)) * 0.5f, x);
  }
  // sinh(a) = (q - 2^(60-2*n)/q) * 2^(n-31)
  unsigned long q = reduced_exp(a, 0);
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
  float a = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (a >= 89.4159927f) {
    return INFINITY;
  }
  if (a < 0x1p-12f) {
    return 1.0f;
  }
  float h = exp_scale(a, -1, 0);
  return a > 8.5f ? h : h + 0.25f/h;
}

//
// t = expm1(2*a), tanh(a) = t/(t+2)
//
float tanhf(float x)
{
  if (isnan(x) || x == 0.0f) {
    return x;
  }
  float a = fabsf(x);
  if (a > 9.2f) {
    return copysignf(1.0f, x);
  }
  if (WORD(a) < 0x3e00) {  // a < 0.125f
    WORD(a) |= 0x8000;
  }
  float t = expm1f(a + a);
  return copysignf(t / (t + 2.0f), x);
}

//
// x = m * 2^e, 0.75 <= m < 1.5
// log(m) = 2 * atanh((m-1)/(m+1))
// c: log1p rounding correction
//
static float logarithm(float x, int base, float c)
{
  unsigned int w = WORD(x);
  if ((w & 0x7fff) == 0 && *((unsigned int *)&x+1) == 0) {
    return -INFINITY;
  }
  if (w & 0x8000) {
    return NAN;
  }
  if (w >= 0x7f80) {
    return x;
  }

  int e = (w >> 7) - 127;
  if (w < 0x80) {
    x *= 0x1p24f;
    e = (WORD(x) >> 7) - 151;
  }
  float m = x;
  WORD(m) = (WORD(m) & 0x007f) | 0x3f80;
  if (WORD(m) >= 0x3fc0) {
    WORD(m) -= 0x0080;
    ++e;
  }

  float d = m - 1.0f;
  float l;
  if ((WORD(d) & 0x7fff) < 0x3900) {
    l = d * (1.0f - 0.5f * d);
  } else {
    l = __cordic_log_core(d);
  }

  if (base == 2) {
    l *= M_LOG2E;
    return e ? (float)e + l : l;
  }
  if (!e) {
    return l + c;
  }
  float fe = (float)e;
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

float log1pf(float x)
{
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

  float u = 1.0f + x;
  // c = rounding error of 1+x
  float c = (x > 1.0f) ? 1.0f - (u - x) : x - (u - 1.0f);
  return logarithm(u, 0, c/u);
}
