//
// Circular CORDIC
// r = x - n * pi/2
//
#include <math.h>
#include "cordic.h"

#define WORD(x) (*(unsigned int *)&(x))

static float trig(float x, int mode)
{
  unsigned int w;

  w = WORD(x) & 0x7fff;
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

  if (w >= 0x3f80) {
    if (mode == 0) return __cordic_rsin(x);
    if (mode == 1) return __cordic_rcos(x);
    return __cordic_rtan(x);
  }

  if (mode == 2) {
    return __cordic_tan_core(x);
  }
  return mode ? __cordic_cos(x) : __cordic_sin(x);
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
