#include <math.h>


#define PI_2_HI  0x1.920000p+0f
#define PI_2_LO  0x1.fb5444p-12f
#define PI_HI    0x1.920000p+1f
#define PI_LO    0x1.fb5444p-11f

// asin(t) = atan(t/sqrt(1-t*t)), |t| <= 0.5
static float kernel_asin(float t)
{
  if (fabsf(t) < 0x1p-12f) {
    return t;
  }
  return atanf(t / sqrtf(1.0f - t * t));
}

// entry: 0.5 < a <= 1 or NaN, 1 - a exact
static float half_asin(float a)
{
  static float t;

  t = kernel_asin(sqrtf((1.0f - a) * 0.5f));
  return t + t;
}

float asinf(float x)
{
  static float a;
  float r;

  a = fabsf(x);

  if (a > 1.0f) {
    return NAN;
  }
  if (a <= 0.5f) {
    return kernel_asin(x);
  }
  r = PI_2_HI + (PI_2_LO - half_asin(a));
  return signbit(x) ? -r : r;
}

float acosf(float x)
{
  static float a;
  float r;

  a = fabsf(x);

  if (a > 1.0f) {
    return NAN;
  }
  if (a <= 0.5f) {
    return PI_2_HI + (PI_2_LO - kernel_asin(x));
  }
  r = half_asin(a);
  return signbit(x) ? PI_HI + (PI_LO - r) : r;
}
