#include <math.h>
#include "cordic.h"

#define PI_2_HI  0x1.920000p+0f
#define PI_2_LO  0x1.fb5444p-12f
#define PI_HI    0x1.920000p+1f
#define PI_LO    0x1.fb5444p-11f
#define PI_4     0x1.921fb6p-1f
#define PI_4_3   0x1.2d97c8p+1f

float atan2f(float y, float x)
{
  float ay;
  static float r;

  if (isnormal(x) && isnormal(y)) {
    static int d;
    d = ilogbf(x) - ilogbf(y);
    if (d >= -13 && d <= 13) {
      return __cordic_atan2_core(y, x);
    }
  } else {
    if (x == 0.0f && y == 0.0f) {
      return copysignf(signbit(x) ? PI_HI + PI_LO : 0.0f, y);
    }
    if (isinf(x) && isinf(y)) {
      return copysignf(signbit(x) ? PI_4_3 : PI_4, y);
    }
  }

  ay = fabsf(y);

  // |atanf argument| <= 1
  if (ay > fabsf(x)) {
    r = PI_2_HI + (PI_2_LO - atanf(x / ay));
    return signbit(y) ? -r : r;
  }

  r = atanf(y / x);
  if (!signbit(x)) {
    return r;
  }
  return signbit(y) ? -(PI_HI + (PI_LO - r)) : PI_HI + (PI_LO + r);
}
