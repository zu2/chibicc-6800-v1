#include <math.h>

//
// Cody–Waite range reduction
//
// LN2_HI: top 12 bits of ln2, so e * LN2_HI is exact
// LN2_LO: the remaining part of ln2
//
#define LN2_HI  0x1.62e000p-1f
#define LN2_LO  0x1.0bfbe8p-15f

// log1p(f) = f - hfsq + s*(hfsq + R), s = f/(2+f), R = z*L(z), z = s*s
#define L0  0x1.555556p-1f
#define L1  0x1.999a6ap-2f
#define L2  0x1.242ce0p-2f
#define L3  0x1.e6587ap-3f

float log1pf(float x)
{
  // |x| < 0x1.6ap-24: log1p(x) rounds to x.
  if ((*(unsigned int *)&x & 0x7fffu) < 0x33b5u) {
    return x;
  }
  if (isnan(x)) {
    return x;
  }
  if (x < -1.0f) {
    return NAN;
  }
  if (x == -1.0f) {
    return -INFINITY;
  }
  if (isinf(x)) {
    return INFINITY;
  }

  int e;
  float f;

  // Ng range reduction: f = (1+x)*2^(-e) - 1
  if (x >= -0.25f && x < 0.5f) {
    e = 0;
    f = x;
  } else {
    float m = frexpf(1.0f + x, &e);
    if (m < 0.75f) {
      e--;
    }
    f = ldexpf(x, -e) + (ldexpf(1.0f, -e) - 1.0f);
  }

  float s = f / (2.0f + f);
  float z = s * s;
  float hfsq = 0.5f * f * f;
  float R = z * (L0 + z * (L1 + z * (L2 + z * L3)));

  if (e == 0) {
    return f - (hfsq - s * (hfsq + R));
  }

  float e_f = (float)e;
  return e_f * LN2_HI - ((hfsq - (s * (hfsq + R) + e_f * LN2_LO)) - f);
}
