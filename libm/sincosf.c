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
  int n;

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

  n = 0;
  if (w >= 0x3f80) {
    n = __reduce_pio2f(x, w, &x);
  }

  if (mode == 2) {
    // tan or -cot of the reduced argument
    if ((WORD(x) & 0x7fff) < 0x3900) {
      return n & 1 ? -1.0f/x : x;
    }
    return n & 1 ? __cordic_cot_core(x) : __cordic_tan_core(x);
  }

  n = (n + mode) & 3;
  x = n & 1 ? __cordic_cos(x) : __cordic_sin(x);
  return n & 2 ? -x : x;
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
