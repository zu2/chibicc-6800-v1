//
// Circular CORDIC
// r = x - n * pi/2
//
#include <math.h>
#include "cordic.h"

#define WORD(x) (*(unsigned int *)&(x))

static float trig(float x, int mode)
{
  unsigned int w = WORD(x) & 0x7fff;
  if (w >= 0x7f80) {
    return (w == 0x7f80 && *((unsigned int *)&x+1) == 0) ? NAN : x;
  }
  if (mode == 0 && w < 0x3a12) {
    return x;
  }
  if (mode == 1 && w < 0x3980) {
    return 1.0f;
  }
  if (mode == 2 && w < 0x3900) {
    return x;
  }

  float r = x;
  int n = 0;
  if (w >= 0x3f80) {
    n = __reduce_pio2f(x, w, &r);
  }

  if (mode == 2) {
    // tan(x) = tan(r) or -cot(r)
    if ((WORD(r) & 0x7fff) < 0x3900) {
      return n & 1 ? -1.0f/r : r;
    }
    return n & 1 ? __cordic_cot_core(r) : __cordic_tan_core(r);
  }

  n = (n + mode) & 3;
  if (n & 1) {
    r = __cordic_cos(r);
  } else {
    r = __cordic_sin(r);
  }
  return n & 2 ? -r : r;
}

float sinf(float x)
{
  return trig(x, 0);
}

float cosf(float x)
{
  return trig(x, 1);
}

float tanf(float x)
{
  return trig(x, 2);
}
