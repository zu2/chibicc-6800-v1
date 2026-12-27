#include <math.h>
#include "cordic.h"


#define PI_2_HI  0x1.920000p+0f
#define PI_2_LO  0x1.fb5444p-12f
#define PI_HI    0x1.920000p+1f
#define PI_LO    0x1.fb5444p-11f

// asin(t), |t| <= 0.625
static float kernel_asin(float t)
{
  if (fabsf(t) < 0x1p-12f || isnan(t)) {
    return t;
  }
  return __cordic_asin_fixed(t);
}

// 0.625 < a <= 1 or NaN
static float half_asin(float a)
{
  if (isnan(a)) {
    return a;
  }
  if (a == 1.0f) {
    return 0.0f;
  }
  return __cordic_half_fixed(a) * 2.0f;
}

float asinf(float x)
{
  static float a;
  float r;

  a = fabsf(x);

  if (a > 1.0f) {
    return NAN;
  }
  if (a <= 0.625f) {
    return kernel_asin(x);
  }
  r = PI_2_HI + (PI_2_LO - half_asin(a));
  return signbit(x) ? -r : r;
}

float acosf(float x)
{
  static float a;

  a = fabsf(x);
  if (a > 1.0f) {
    return NAN;
  }
  if (isnan(x)) {
    return x;
  }
  if (a < 0x1p-12f) {
    return PI_2_HI + (PI_2_LO - x);
  }
  if (a == 1.0f) {
    return signbit(x) ? PI_HI + PI_LO : 0.0f;
  }
  return __cordic_half_fixed(x) * 2.0f;
}
