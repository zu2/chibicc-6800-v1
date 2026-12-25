#include <math.h>

//
// f = m-1, s = f/(m+1), z = s*s
// h = 3*f/2
// log2(m) = h + s*(P(z) - h)
//
// P(z) = 2/ln(2)*(1 + z/3 + z*z/5 + ...) - 3
//      = (2/ln(2) - 3) + 2*z/(3*ln(2)) + 2*z*z/(5*ln(2)) + ...
//      ≒ LL[n][2] + LL[n][1]*z + LL[n][0]*z*z
//
// popcount(mant(LL[n][0])) <= 6, for speed.
//

static const float LL[4][3] = {
  { 0x1.2a0000p-1f, 0x1.ec6eb0p-1f, -0x1.d57134p-4f },  // 0 <= z < 1/128
  { 0x1.2f0000p-1f, 0x1.ec5a98p-1f, -0x1.d57090p-4f },  // 1/128 <= z < 1/64
  { 0x1.344020p-1f, 0x1.ec3084p-1f, -0x1.d56deap-4f },  // 1/64 <= z < 3/128
  { 0x1.390000p-1f, 0x1.ebf828p-1f, -0x1.d568aep-4f },  // 3/128 <= z
};

#define HIGH16(v) (*(unsigned int *)&(v))
#define LOW16(v)  (*((unsigned int *)&(v) + 1))

#define W_INF     0x7f80u
#define W_NORMAL  0x0080u   // smallest normal number
#define W_SQRT2   0x3fb5u   // split point, rounded down to a 16 bit boundary
#define W_ONE     0x3f80u   // 1.0
#define W_STEP    0x0080u   // one step of the exponent field

float log2f(float x)
{
  unsigned int w, a;

  w = HIGH16(x);
  a = w & 0x7fffu;
  if (a >= W_INF) {
    if (a == W_INF && LOW16(x) == 0u && (w & 0x8000u) == 0u) {
      return INFINITY;
    }
    return NAN;
  }
  if (a == 0u && LOW16(x) == 0u) {
    return -INFINITY;
  }
  if (w & 0x8000u) {
    return NAN;
  }

  int e = ilogbf(x);
  float m = (a < W_NORMAL) ? ldexpf(x, -e) : x;

  // Precise range reduction: [0x1.6ap-1, 0x1.6ap+0)
  HIGH16(m) = (HIGH16(m) & 0x007fu) | W_ONE;
  if (HIGH16(m) >= W_SQRT2) {
    HIGH16(m) -= W_STEP;
    e++;
  }

  static float f, z, h;

  f = m - 1.0f;
  float s = f / (m + 1.0f);
  z = s * s;
  // h = f/2: f == 0 || |f| >= 0x1p-24
  h = f;
  if (HIGH16(h) != 0u) {
    HIGH16(h) -= 0x0080u;
  }
  h += f;

  static const float *ll;
  if (HIGH16(z) < 0x3c00u) {         // z < 1/128
    ll = LL[0];
  } else if (HIGH16(z) < 0x3c80u) {  // z < 1/64
    ll = LL[1];
  } else if (HIGH16(z) < 0x3cc0u) {  // z < 3/128
    ll = LL[2];
  } else {
    ll = LL[3];
  }

  float p = h + s * (__polyf(z, ll, 2) - h);

  if (e == 0) {
    return p;
  }
  return (float)e + p;
}
