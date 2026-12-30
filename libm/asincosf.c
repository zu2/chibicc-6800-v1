#include <math.h>


// asin(t) = t + t*v*Q(v), v = t*t, minimax fit on |t| <= 0.5
#define Q0  0x1.5555c6p-3f
#define Q1  0x1.330384p-4f
#define Q2  0x1.74479ep-5f
#define Q3  0x1.8ebe24p-6f
#define Q4  0x1.56e21cp-5f

static const float QQ[5] = {
  Q4, Q3, Q2, Q1, Q0,
};

#define PI_2_HI  0x1.920000p+0f
#define PI_2_LO  0x1.fb5444p-12f
#define PI_HI    0x1.920000p+1f
#define PI_LO    0x1.fb5444p-11f

static float kernel_asin(float t)
{
  static float v;

  v = t * t;
  return t + (t * v) * __polyf(v, QQ, 4);
}

// entry: 0.5 < a <= 1 or NaN, 1 - a exact
static float half_asin(float a)
{
  static float t;

  t = kernel_asin(sqrtf((1.0f - a) * 0.5f));
  return t + t;
}

// asin(a) = a + G(0.75 - u), u = sqrt(2*(1-a))
// 0.5 < a <= 0.84375
static const float GG[] = {
  -0x1.c80000p-7f,
  0x1.528000p-6f,
  -0x1.0ac000p-5f,
  0x1.3f5c00p-4f,
  0x1.877ee0p-2f,
  0x1.509becp-2f,
  0x1.5500dep-4f,
};

float asinf(float x)
{
  static float a;

  a = fabsf(x);

  if (a > 1.0f) {
    return NAN;
  }
  if (a <= 0.5f) {
    return kernel_asin(x);
  }
  static float z, u;

  z = (1.0f - a) * 0.5f;
  u = 2.0f * sqrtf(z);
  if (a <= 0.84375f) {
    return copysignf(a + __polyf(0.75f - u, GG, 6), x);
  }
  return copysignf(1.5f + ((0x1.21fb54p-4f - (u * z) * __polyf(z, QQ, 4)) - u), x);
}

float acosf(float x)
{
  float a = fabsf(x);
  float r;

  if (a > 1.0f) {
    return NAN;
  }
  if (a <= 0.5f) {
    return PI_2_HI + (PI_2_LO - kernel_asin(x));
  }
  r = half_asin(a);
  return signbit(x) ? PI_HI + (PI_LO - r) : r;
}
