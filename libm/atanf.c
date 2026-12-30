#include <math.h>

// atan(x) = x + x^3*P(x*x), 0 <= x <= 0.5
#define P1  -0x1.5554f4p-2f
#define P2  0x1.997574p-3f
#define P3  -0x1.22157ep-3f
#define P4  0x1.9e54f8p-4f
#define P5  -0x1.9f06c8p-5f

#define PI_2_HI  0x1.920000p+0f
#define PI_2_LO  0x1.fb5444p-12f

static const float PP[] = { P5, P4, P3, P2, P1 };

// atan(x) = x + Q(x - 0.75)
// 0.5 <= x <= 1
static const float QQ[] = {
  0x1.220000p-7f,
  0x1.b00000p-6f,
  -0x1.0c6800p-4f,
  0x1.c3c400p-5f,
  0x1.ec2a80p-5f,
  -0x1.3a9300p-2f,
  -0x1.70a3d8p-2f,
  -0x1.b4382cp-4f,
};

// atan(x) = x/2 + R(x - 1.5)
// 1 < x <= 2
static const float RR[] = {
  0x1.410000p-10f,
  -0x1.1a8000p-9f,
  0x1.d64000p-10f,
  0x1.196000p-9f,
  -0x1.134600p-6f,
  0x1.c95e00p-5f,
  -0x1.22d730p-3f,
  -0x1.89d89ap-3f,
  0x1.dcc2f4p-3f,
};

float atanf(float x)
{
  if (isnan(x)) {
    return x;
  }

  static float a;
  a = fabsf(x);
  if (a == INFINITY) {
    return copysignf(PI_2_HI + PI_2_LO, x);
  }

  static int inv;
  inv = a > 1.0f;
  if (inv) {
    if (a <= 2.0f) {
      return copysignf(0.5f * a + __polyf(a - 1.5f, RR, 8), x);
    }
    a = 1.0f / a;
  } else if (a >= 0.5f) {
    return copysignf(a + __polyf(a - 0.75f, QQ, 7), x);
  }

  static float r;
  static float a2;
  a2 = a * a;
  r = a + (a * a2) * __polyf(a2, PP, 4);
  if (inv) {
    r = PI_2_HI + (PI_2_LO - r);
  }

  return copysignf(r, x);
}
