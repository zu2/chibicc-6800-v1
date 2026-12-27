#include <math.h>
#include "cordic.h"

#define WORD(x) (*(unsigned int *)&(x))

float atanf(float x)
{
  static unsigned int sign;
  static unsigned int w;
  static float r;

  sign = WORD(x) & 0x8000;
  WORD(x) &= 0x7fff;
  w = WORD(x);

  if (w < 0x3900 || w > 0x7f80 || (w == 0x7f80 && *((unsigned int *)&x+1))) {
    WORD(x) |= sign;
    return x;
  }

  if (w == 0x3f80 && *((unsigned int *)&x+1) == 0) {
    x = M_PI_4;
  } else if (w >= 0x3f80) {
    // atan(x) = pi/2 - atan(1/x), x > 1
    r = 1.0f/x;
    x = M_PI_2 - (((WORD(r) < 0x3900) ? r : __cordic_atan_core(r)) + 0x1.777a5cp-25f);
  } else {
    x = __cordic_atan_core(x);
  }

  WORD(x) |= sign;
  return x;
}
