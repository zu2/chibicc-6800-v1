//
// sinhf(x) = (e^x - e^-x) / 2
//
// a = |x|,  e^a = e^r * 2^n,  r = a - n * ln2
//
// z = r * 2^30           Q30
// y = __u32exp(z)        y = e^r * 2^30
// sinh(a) = (y - 2^(60-2*n)/y) * 2^(n-31)
//
#include <float.h>
#include <math.h>

// 89.4159927f is the smallest float such that sinh(x) rounds to infinity
#define SINH_THRESHOLD 89.4159927f

// |x| < 2^-11: x itself is correct to under 1 ulp
#define SINH_SMALL 0x1.p-11f

// sinh(x) - x = x^3 * (S0 + S1*x^2 + S2*x^4 + S3*x^6),  |x| < SINH_POLY
#define SINH_POLY 0x1.p+0f
#define S0 0x1.555556p-3f
#define S1 0x1.11111ep-7f
#define S2 0x1.a000e8p-13f
#define S3 0x1.79ab04p-19f

#define QLN2 0x2C5C85FEL       // round(ln2 * 2^30)

#define INV_LN2 0x1.715476p+0f

static const float SS[4] = { S3, S2, S1, S0 };

static long z;
static unsigned long y;
static unsigned char n;

float sinhf(float x)
{
  if (isnan(x)) {
    return x;
  }
  if (x >= SINH_THRESHOLD) {
    return INFINITY;
  }
  if (x <= -SINH_THRESHOLD) {
    return -INFINITY;
  }

  float a = fabsf(x);
  if (a < SINH_SMALL) {
    return x;
  }
  if (a < SINH_POLY) {
    float x2 = x * x;
    return x + (x * x2) * __polyf(x2, SS, 3);
  }

  n = (unsigned char)(a * INV_LN2);
  int e;
  unsigned long m = __frexpf_l(a, &e);
  // n * QLN2 = n * 0x2c5c8600 - 2*n
  // modulo 2^32
  unsigned int lo = n * 0x86;
  unsigned int hi = ((unsigned int)(n * 0x2c) << 8)
                  + n * 0x5c + (lo >> 8);
  unsigned long p = ((unsigned long)hi << 16)
                  | (unsigned int)(lo << 8);
  z = (long)((m << (e + 30)) - p + 2*n);
  if (z < 0) {
    z += QLN2;
    n--;
  }
  y = __u32exp((unsigned long)z);

  // n >= 13: 2^(60-2*n)/y <= 16
  if (n < 13) {
    y -= (unsigned long)(1.0f / __ldexpf_ul(y, 2*n - 60));
  }
  return copysignf(__ldexpf_ul(y, n - 31), x);
}
