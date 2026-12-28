#include <math.h>
#include "cordic.h"

float atanf(float x)
{
  static float a;

  a = fabsf(x);
  if (a < 0x1p-13f || isnan(x)) {
    return x;
  }
  if (a == 1.0f) {
    a = M_PI_4;
  } else if (a < 1.0f) {
    a = __cordic_atan_core(a);
  } else if (a < 0x1p14f) {
    a = __cordic_atan2_core(a, 1.0f);
  } else {
    a = M_PI_2 - (1.0f/a + 0x1.777a5cp-25f);
  }
  return copysignf(a, x);
}
