//
// Circular and hyperbolic CORDIC
// J. S. Walther, A Unified Algorithm for Elementary Functions (1971)
// Non-reentrant: static locals for speed
// No additional zero page
//
#include <math.h>
#include <stdint.h>
#ifndef __CHIBICC_6800__
#undef M_LOG2E
#define M_LOG2E 0x1.715476p+0f
#undef M_PI
#define M_PI 0x1.921fb6p+1f
#undef M_PI_2
#define M_PI_2 0x1.921fb6p+0f
#undef M_PI_4
#define M_PI_4 0x1.921fb6p-1f
#endif
// Circular rotation gain, indexed by starting stage.
static const uint32_t cg[] = {
  0x1922c496, 0x2426a4ea, 0x28ce2005, 0x2a2f1372, 0x2a8b7a00, 0x2aa2d9c3,
  0x2aa8b625, 0x2aaa2d84, 0x2aaa8b61, 0x2aaaa2d8, 0x2aaaa8b6, 0x2aaaaa2e,
  0x2aaaaa8b, 0x2aaaaaa3, 0x2aaaaaa9, 0x2aaaaaaa, 0x2aaaaaab
};

#define ONE 0x40000000UL

// Round x / 2^n to nearest, ties to even.
static int32_t rshift(int32_t x, unsigned int n)
{
  static int32_t q;
  if (n == 0) {
    return x;
  }
  if (n >= 32) {
    return 0;
  }

  // Guard bit and sticky bits: ties to even.
  q = x >> (n - 1);
  if ((q & 1) && ((q & 2) || ((uint32_t)q << (n - 1)) != (uint32_t)x)) {
    return (q >> 1) + 1;
  }
  return q >> 1;
}

// a/b in Q30, 0 < b < 2^31, a/b < 4.
static uint32_t ratio(uint32_t a, uint32_t b)
{
  static uint32_t q;
  static unsigned char i;
  q = 0;
  while (a >= b) {
    a -= b;
    ++q;
  }
  for (i = 30; i; --i) {
    a <<= 1;
    q <<= 1;
    if (a >= b) {
      a -= b;
      ++q;
    }
  }
  return q;
}

typedef struct {
  uint32_t m;
  signed char e;
  unsigned char n, negative;
} Angle;

typedef struct {
  int32_t s, c;
  signed char es, ec;
} Pair;

static Angle angle;
static Pair result;

// 2/pi, exponent-indexed 8-bit windows.
static const unsigned char two_over_pi[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x01, 0x02, 0x05, 0x0a, 0x14, 0x28,
  0x51, 0xa2, 0x45, 0x8b, 0x17, 0x2f, 0x5f, 0xbe,
  0x7c, 0xf9, 0xf3, 0xe6, 0xcc, 0x98, 0x30, 0x60,
  0xc1, 0x83, 0x06, 0x0d, 0x1b, 0x36, 0x6d, 0xdb,
  0xb7, 0x6e, 0xdc, 0xb9, 0x72, 0xe4, 0xc9, 0x93,
  0x27, 0x4e, 0x9c, 0x39, 0x72, 0xe4, 0xc8, 0x91,
  0x22, 0x44, 0x88, 0x10, 0x20, 0x41, 0x82, 0x05,
  0x0a, 0x15, 0x2a, 0x54, 0xa9, 0x52, 0xa5, 0x4a,
  0x94, 0x29, 0x53, 0xa7, 0x4f, 0x9f, 0x3f, 0x7f,
  0xfe, 0xfc, 0xf8, 0xf0, 0xe1, 0xc2, 0x84, 0x09,
  0x13, 0x27, 0x4e, 0x9d, 0x3a, 0x75, 0xea, 0xd5,
  0xab, 0x57, 0xaf, 0x5f, 0xbe, 0x7d, 0xfa, 0xf4,
  0xe8, 0xd1, 0xa3, 0x47, 0x8f, 0x1f, 0x3e, 0x7d,
  0xfa, 0xf5, 0xea, 0xd4, 0xa9, 0x53, 0xa6, 0x4d,
  0x9a, 0x34, 0x69, 0xd3, 0xa6, 0x4d, 0x9b, 0x37,
  0x6e, 0xdd, 0xbb, 0x77, 0xee, 0xdc, 0xb8, 0x70,
  0xe0, 0xc0, 0x81, 0x03, 0x06, 0x0d, 0x1b, 0x36,
  0x6d, 0xdb, 0xb6, 0x6d, 0xdb, 0xb6, 0x6c, 0xd8,
  0xb1, 0x62, 0xc5, 0x8a, 0x14, 0x29, 0x52, 0xa5,
  0x4a, 0x95, 0x2b, 0x56, 0xac, 0x59, 0xb3, 0x66,
  0xcc, 0x99, 0x32, 0x64, 0xc9, 0x93, 0x27, 0x4f,
  0x9e, 0x3c, 0x78, 0xf1, 0xe2, 0xc4, 0x88, 0x10,
  0x21, 0x43, 0x87, 0x0e, 0x1c, 0x39, 0x72, 0xe4,
};

// x = (n + r) * pi/2; |r| = m * 2^(e-32).
// x < 1: apply exponent after multiplication.
static void reduce(float x)
{
  static uint32_t hi, lo, m;
  static uint16_t p;
  static union {
    unsigned char b[10];
    uint32_t w[2];
  } product;
  static unsigned char carry, digit;
  static signed char i;
  static int ex;
  static unsigned char j, off, window;

  m = __frexpf_l(x, &ex);
  ex += 23;
  off = ex < 0 ? 0 : ex;
  // Schoolbook multiplication in base 256.
  // 255*255 + 255 + 255 fits in uint16_t.
  for (i = 0; i < 10; i++) {
    product.b[i] = 0;
  }
  for (j = 0; j < 3; j++) {
    digit = m;
    m >>= 8;
    carry = 0;
    window = off + 72;
    for (i = 9 - j; i >= 0; i--, window -= 8) {
      p = (uint16_t)two_over_pi[window] * (uint16_t)digit + product.b[i] + carry;
      product.b[i] = p;
      carry = p >> 8;
    }
  }

#ifdef __CHIBICC_6800__
  hi = product.w[0];
  lo = product.w[1];
#else
  hi = ((uint32_t)product.b[0] << 24) | ((uint32_t)product.b[1] << 16)
     | ((uint32_t)product.b[2] << 8) | product.b[3];
  lo = ((uint32_t)product.b[4] << 24) | ((uint32_t)product.b[5] << 16)
     | ((uint32_t)product.b[6] << 8) | product.b[7];
#endif

  angle.e = 2;
  angle.negative = 0;
  angle.n = 0;
  if (ex < 0) {
    angle.e += ex;
  } else {
    angle.n = hi >> 30;
    hi &= 0x3fffffffUL;
    if (hi & 0x20000000UL) {
      angle.n = (angle.n + 1) & 3;
      angle.negative = 1;
      lo = -lo;
      hi = (-hi - (lo != 0)) & 0x3fffffffUL;
    }
  }

  if (!(hi | lo)) {
    angle.m = 0;
    angle.e = 0;
    return;
  }
  while (!(hi & 0x80000000UL)) {
    hi = (hi << 1) | (lo >> 31);
    lo <<= 1;
    --angle.e;
  }
  angle.m = hi;
}

// atan(2^-i) * 2^i / (pi/2), Q30.
static const uint32_t ca[] = {
  0x20000000, 0x25c80a3b, 0x27ece16d, 0x28888ea1, 0x28b0d431, 0x28bafc2b,
  0x28bd8797, 0x28be2a89, 0x28be5347, 0x28be5d76, 0x28be6002, 0x28be60a5,
  0x28be60ce, 0x28be60d8, 0x28be60db, 0x28be60db, 0x28be60dc
};

// Circular rotation in difference coordinates, both Q30.
// s = sin(r)*2^k, d = (1-cos(r))*2^(2*k), angle in pi/2 units.
static void rotate(uint32_t m, signed char e)
{
  static uint32_t z, s, d, theta, unit;
  static int32_t ds, dd;
  static unsigned char k, j, i;

  k = -e;
  d = cg[k < 16 ? k : 16];
  z = m >> 2;
  if ((m & 3) > 2 || ((m & 3) == 2 && (z & 1))) {
    ++z;
  }
  s = 0;
  for (unit = ONE, j = 0, i = k; j < 31; unit >>= 1, i++, j++) {
    theta = ca[i < 16 ? i : 16];
    ds = unit - rshift(d, i + k);
    dd = rshift(s, j);
    if ((int32_t)z < 0) {
      s -= ds;
      d -= dd;
      z += theta;
    } else {
      s += ds;
      d += dd;
      z -= theta;
    }
    z <<= 1;
  }
  result.s = s;
  result.c = ONE - rshift(d, 2 * k);
  result.es = e - 30;
  result.ec = -30;
}

static void circle(float x)
{
  reduce(x);
  rotate(angle.m, angle.e);

  if (angle.negative) {
    result.s = -result.s;
  }
  if (angle.n & 1) {
    static int32_t v;
    static signed char e;
    v = result.s;
    e = result.es;
    result.s = result.c;
    result.c = -v;
    result.es = result.ec;
    result.ec = e;
  }
  if (angle.n & 2) {
    result.s = -result.s;
    result.c = -result.c;
  }
}

float sinf(float x)
{
  static float y;
  if (isnan(x)) {
    return x;
  }
  if (isinf(x)) {
    return NAN;
  }
  if (fabsf(x) < 0x1.24p-11f) {
    return x;
  }
  circle(fabsf(x));
  y = __ldexpf_l(result.s, result.es);
  return signbit(x) ? -y : y;
}

float cosf(float x)
{
  if (isnan(x)) {
    return x;
  }
  if (isinf(x)) {
    return NAN;
  }
  if (fabsf(x) < 0x1p-12f) {
    return 1.0f;
  }
  circle(fabsf(x));
  return __ldexpf_l(result.c, result.ec);
}

float tanf(float x)
{
  static float y;
  if (isnan(x)) {
    return x;
  }
  if (isinf(x)) {
    return NAN;
  }
  if (fabsf(x) < 0x1p-13f) {
    return x;
  }
  reduce(fabsf(x));
  rotate(angle.m, angle.e);
  if (angle.n & 1) {
    y = __ldexpf_ul(ratio(result.c, result.s), result.ec - result.es - 30);
    y = -y;
  } else {
    y = __ldexpf_ul(ratio(result.s, result.c), result.es - result.ec - 30);
  }
  if (angle.negative) {
    y = -y;
  }
  return signbit(x) ? -y : y;
}

// atanh(2^-i) * 2^i, Q30 (Q31 for base 10).
static const uint32_t hn[] = {
  0x00000000UL, 0x464fa9ebUL, 0x4162bbeaUL, 0x40562472UL, 0x4015622bUL, 0x40055622UL,
  0x40015562UL, 0x40005556UL, 0x40001555UL, 0x40000555UL, 0x40000155UL, 0x40000055UL,
  0x40000015UL, 0x40000005UL, 0x40000001UL, 0x40000000UL, 0x40000000UL
};
static const uint32_t h2[] = {
  0x00000000UL, 0x6570068eUL, 0x5e54e37bUL, 0x5cd16489UL, 0x5c73f723UL, 0x5c5cd07fUL,
  0x5c570a18UL, 0x5c5598b2UL, 0x5c553c5cUL, 0x5c552546UL, 0x5c551f81UL, 0x5c551e10UL,
  0x5c551db3UL, 0x5c551d9cUL, 0x5c551d97UL, 0x5c551d95UL, 0x5c551d95UL
};
static const uint32_t h10[] = {
  0x00000000UL, 0x3d124f2dUL, 0x38cb1464UL, 0x37e1c8adUL, 0x37a988f8UL, 0x379b98c6UL,
  0x37981eb0UL, 0x3797404aUL, 0x379708b2UL, 0x3796faccUL, 0x3796f753UL, 0x3796f674UL,
  0x3796f63dUL, 0x3796f62fUL, 0x3796f62bUL, 0x3796f62bUL, 0x3796f62aUL
};
static const uint32_t cv[] = {
  0x3243f6a9UL, 0x3b58ce0bUL, 0x3eb6ebf2UL, 0x3fab7535UL, 0x3feab76eUL, 0x3ffaab77UL,
  0x3ffeaab7UL, 0x3fffaaabUL, 0x3fffeaabUL, 0x3ffffaabUL, 0x3ffffeabUL, 0x3fffffabUL,
  0x3fffffebUL, 0x3ffffffbUL, 0x3fffffffUL, 0x40000000UL, 0x40000000UL
};
// Hyperbolic rotation angles, rounded to Q29.
static const uint32_t en[] = {
  0x00000000UL, 0x2327d4f6UL, 0x20b15df5UL, 0x202b1239UL, 0x200ab116UL, 0x2002ab11UL,
  0x2000aab1UL, 0x20002aabUL, 0x20000aaaUL, 0x200002aaUL, 0x200000aaUL, 0x2000002aUL,
  0x2000000aUL, 0x20000002UL, 0x20000000UL, 0x20000000UL, 0x20000000UL
};
static const uint32_t e2[] = {
  0x00000000UL, 0x32b80347UL, 0x2f2a71beUL, 0x2e68b244UL, 0x2e39fb92UL, 0x2e2e6840UL,
  0x2e2b850cUL, 0x2e2acc59UL, 0x2e2a9e2eUL, 0x2e2a92a3UL, 0x2e2a8fc0UL, 0x2e2a8f08UL,
  0x2e2a8edaUL, 0x2e2a8eceUL, 0x2e2a8eccUL, 0x2e2a8ecaUL, 0x2e2a8ecaUL
};
static const uint32_t e10[] = {
  0x00000000UL, 0x0f4493cbUL, 0x0e32c519UL, 0x0df8722bUL, 0x0dea623eUL, 0x0de6e632UL,
  0x0de607acUL, 0x0de5d012UL, 0x0de5c22cUL, 0x0de5beb3UL, 0x0de5bdd5UL, 0x0de5bd9dUL,
  0x0de5bd8fUL, 0x0de5bd8cUL, 0x0de5bd8bUL, 0x0de5bd8bUL, 0x0de5bd8aUL
};

// Difference-coordinate gain, indexed by starting stage.
static const uint32_t hg[] = {
  0xd47a1c8UL, 0x351e8720UL, 0x2ed20bb2UL, 0x33451a03UL, 0x4af79f50UL, 0x2ab29ec3UL,
  0x2aad1f69UL, 0x2aad27d9UL, 0x2ab2c9faUL, 0x2acab283UL, 0x2b2aaca5UL, 0x2caaab2eUL,
  0x32aaaad1UL, 0x4aaaaabeUL, 0x2aaaaaadUL, 0x2aaaaaabUL, 0x2aaaaaabUL
};

#define LN2_HI 0x1.62e400p-1f
#define LN2_LO 0x1.7f7d1cp-20f
#define L10_2_HI 0x1.344000p-2f
#define L10_2_LO 0x1.3509f8p-18f

// Hyperbolic rotation in difference coordinates, both Q30.
// a = r*ln(base), s = sinh(a)*2^k, d = (cosh(a)-1)*2^(2*k).
// Scale d by 2^-k on return, so both results have the same exponent.
static int32_t hs, hd;
static unsigned char hk;

static void rotate_hyperbolic(float r, const uint32_t *table)
{
  static int32_t ds, t;
  static uint32_t z, unit;
  static unsigned char i, j, rep;
  static unsigned char k;
  static int e;
  z = __frexpf_l(r, &e);
  if (!z) {
    hs = hd = hk = 0;
    return;
  }
  // 2^-29 <= |r| <= 0.5.
  k = -(unsigned char)e - 24;
  if (table == e10) {
    // One extra bit for significand < 1.5.
    --k;
    if ((unsigned char)(*(uint32_t *)&r >> 16) & 0x40) {
      --k;
    }
  }
  hd = hg[k < 16 ? k : 16];
  hs = 0;
  i = k;
  j = 0;
  unit = ONE;
  if (!k) {
    i = j = 1;
    unit = ONE >> 1;
  }
  z <<= e + 29 + i;
  for (; j <= 30; unit >>= 1, ++i, ++j) {
    t = table[i < 16 ? i : 16];
    if (i == 4 || i == 13 || i == 40) {
      rep = 2;
    } else {
      rep = 1;
    }
    do {
      ds = unit + rshift(hd, i + k);
      if ((int32_t)z >= 0) {
        hd += rshift(hs, j);
        hs += ds;
        z -= t;
      } else {
        hd -= rshift(hs, j);
        hs -= ds;
        z += t;
      }
    } while (--rep);
    z <<= 1;
  }
  hd = rshift(hd, k);
  hk = k;
}

// x = n * ln(2) + r.
static float reduce_exp(float x, int *n)
{
  static float fn;
  *n = (int)roundf(x * M_LOG2E);
  fn = (float)*n;
  return (x - fn * LN2_HI) - fn * LN2_LO;
}

float expf(float x)
{
  static int n;
  if (isnan(x)) {
    return x;
  }
  if (x >= 0x1.62e430p+6f) {
    return INFINITY;
  }
  if (x < -0x1.9fe368p+6f) {
    return 0.0f;
  }
  if (fabsf(x) < 0x1p-26f) {
    return 1.0f;
  }
  rotate_hyperbolic(reduce_exp(x, &n), en);
  return __ldexpf_ul(ONE + rshift(hs + hd, hk), n - 30);
}

float exp2f(float x)
{
  static int n;
  if (isnan(x)) {
    return x;
  }
  if (x >= 128.0f) {
    return INFINITY;
  }
  if (x <= -150.0f) {
    return 0.0f;
  }
  if (fabsf(x) < 0x1p-26f) {
    return 1.0f;
  }
  n = (int)roundf(x);
  rotate_hyperbolic(x - (float)n, e2);
  return __ldexpf_ul(ONE + rshift(hs + hd, hk), n - 30);
}

float exp10f(float x)
{
  static int n;
  static float fn;
  if (isnan(x)) {
    return x;
  }
  if (x >= 38.531841f) {
    return INFINITY;
  }
  if (x < -0x1.693c6ap+5f) {
    return 0.0f;
  }
  if (fabsf(x) < 0x1p-27f) {
    return 1.0f;
  }
  n = (int)roundf(x * 0x1.a934f0p+1f);
  fn = (float)n;
  rotate_hyperbolic((x - fn * L10_2_HI) - fn * L10_2_LO, e10);
  return __ldexpf_ul(ONE + rshift(hs + hd, hk), n - 30);
}

float expm1f(float x)
{
  static int n;
  static uint32_t p;
  if (isnan(x)) {
    return x;
  }
  if (x >= 0x1.62e430p+6f) {
    return INFINITY;
  }
  if (x <= -0x1.154246p+4f) {
    return -1.0f;
  }
  if (fabsf(x) < 0x1p-25f) {
    return x;
  }
  rotate_hyperbolic(reduce_exp(x, &n), en);
  if (!n) {
    return __ldexpf_l(hs + hd, -hk - 30);
  }
  p = ONE + rshift(hs + hd, hk);
  if (n >= 31) {
    return __ldexpf_ul(p, n - 30);
  }
  if (n > 0) {
    return __ldexpf_ul(p - (ONE >> n), n - 30);
  }
  return __ldexpf_l(rshift(p, -n) - (int32_t)ONE, -30);
}

// Align exp(a) and exp(-a) before sum/difference.
static void hyperbola(float a)
{
  static int n;
  static uint32_t p, q;
  rotate_hyperbolic(reduce_exp(a, &n), en);
  if (!n) {
    result.s = hs;
    result.c = ONE + rshift(hd, hk);
    result.es = -hk - 30;
    result.ec = -30;
    return;
  }
  p = ONE + rshift(hs + hd, hk);
  q = rshift(ONE + rshift(hd - hs, hk), 2 * n);
  result.s = p - q;
  result.c = p + q;
  result.es = result.ec = n - 31;
}

float sinhf(float x)
{
  static float a;
  a = fabsf(x);
  if (!isfinite(x)) {
    return x;
  }
  if (a >= 89.4159927f) {
    return copysignf(INFINITY, x);
  }
  if (a < 0x1p-12f) {
    return x;
  }
  hyperbola(a);
  return copysignf(__ldexpf_ul(result.s, result.es), x);
}

float coshf(float x)
{
  static float a;
  a = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (a >= 89.4159927f) {
    return INFINITY;
  }
  if (a < 0x1p-13f) {
    return 1.0f;
  }
  hyperbola(a);
  return __ldexpf_ul(result.c, result.ec);
}

float tanhf(float x)
{
  static float a;
  a = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (a < 0x1p-13f) {
    return x;
  }
  if (a >= 0x1.205968p+3f) {
    return copysignf(1.0f, x);
  }
  hyperbola(a);
  return copysignf(__ldexpf_ul(ratio(result.s, result.c),
                             result.es - result.ec - 30), x);
}

// Normalized coordinate: m * 2^(e-30), 2^29 <= m < 2^30.
typedef struct {
  uint32_t m;
  int e;
} Scaled;

static void coordinate(float x, Scaled *s)
{
  s->m = (uint32_t)__frexpf_l(x, &s->e) << 6;
  s->e += 24;
}

// Circular vectoring: X in Q30, Y in Q30 scaled by 2^k.
// In stage i, y represents Y * 2^(i-1).
// Result angle in Q30 scaled by 2^k.
static uint32_t vector_circular(int32_t x, int32_t y, int k)
{
  static int32_t dx;
  static uint32_t z, t;
  static int i;
  static signed char j;
  z = 0;
  i = k > 1 ? k - 1 : 1;
  y = rshift(y, k + 1 - i);
  for (j = i - k; j <= 30; ++i, ++j) {
    t = cv[i < 16 ? i : 16];
    if (j < 0) {
      t = t + t;
    } else {
      t = (uint32_t)rshift(t, j);
    }
    dx = rshift(y, 2 * i - 1);
    if (y >= 0) {
      y = (uint32_t)y * 2 - x;
      x += dx;
      z += t;
    } else {
      y = (uint32_t)y * 2 + x;
      x -= dx;
      z -= t;
    }
  }
  return z;
}

// Hyperbolic vectoring: X in Q30, Y in Q30 scaled by 2^k.
// In stage i, y represents Y * 2^(i-1).
// Result angle in Q30 (Q31 for base 10) scaled by 2^k.
static uint32_t vector_hyperbolic(int32_t x, int32_t y, unsigned char k, const uint32_t *table)
{
  static int32_t dx;
  static uint32_t z, t;
  static unsigned char i;
  static signed char j;
  static unsigned char rep;
  z = 0;
  i = k > 1 ? k - 1 : 1;
  y = rshift(y, k + 1 - i);
  for (j = i - k; j <= 30; ++i, ++j) {
    t = table[i < 16 ? i : 16];
    if (j < 0) {
      t = t + t;
    } else {
      t = (uint32_t)rshift(t, j);
    }
    if (i == 4 || i == 13 || i == 40) {
      rep = 2;
    } else {
      rep = 1;
    }
    do {
      dx = rshift(y, 2 * i - 1);
      if (y >= 0) {
        y = (uint32_t)y * 2 - x;
        x -= dx;
        z += t;
      } else {
        y = (uint32_t)y * 2 + x;
        x += dx;
        z -= t;
      }
      // A repeated stage retains the same y scale.
      if (--rep) {
        y = rshift(y, 1);
      } else {
        break;
      }
    } while (1);
  }
  return z;
}

// log_base(1+d), |d| <= 0.5.  (2+d, d) without rounded float sum.
static float log_mantissa(float d, const uint32_t *table)
{
  static Scaled y;
  static int32_t x;
  static uint32_t z;
  static unsigned char k;
  if (d == 0.0f) {
    return d;
  }
  coordinate(fabsf(d), &y);
  if (signbit(d)) {
    k = 1 - y.e;
    x = ONE - rshift(y.m, k);
  } else {
    k = 2 - y.e;
    x = (ONE >> 1) + rshift(y.m, k);
  }
  z = vector_hyperbolic(x, y.m, k, table);
  return copysignf(__ldexpf_ul(z, 1 - k - (table == h10 ? 31 : 30)), d);
}

static float logarithm(float x, const uint32_t *table)
{
  static int e;
  static float m, l;
  if (isnan(x)) {
    return x;
  }
  if (x == 0.0f) {
    return -INFINITY;
  }
  if (x < 0.0f) {
    return NAN;
  }
  if (isinf(x)) {
    return x;
  }
  m = frexpf(x, &e);
  if (m < 0x1.6a09e8p-1f) {
    m *= 2.0f;
    --e;
  }
  l = log_mantissa(m - 1.0f, table);
  if (!e) {
    return l;
  }
  if (table == h2) {
    return (float)e + l;
  }
  if (table == h10) {
    return (float)e * L10_2_HI + (l + (float)e * L10_2_LO);
  }
  return (float)e * LN2_HI + (l + (float)e * LN2_LO);
}

float logf(float x)
{
  return logarithm(x, hn);
}

float log2f(float x)
{
  return logarithm(x, h2);
}

float log10f(float x)
{
  return logarithm(x, h10);
}

float log1pf(float x)
{
  static float t, z, l;
  static int e;
  if (isnan(x) || x == 0.0f) {
    return x;
  }
  if (x < -1.0f) {
    return NAN;
  }
  if (x == -1.0f) {
    return -INFINITY;
  }
  if (isinf(x)) {
    return x;
  }
  // |x| < 0x1.6ap-24: log1p(x) rounds to x.
  if (fabsf(x) < 0x1.6ap-24f) {
    return x;
  }
  if (x >= -0.25f && x <= 0.5f) {
    return log_mantissa(x, hn);
  }
  if (x >= 0x1p24f) {
    return logf(x);
  }
  if (frexpf(1.0f + x, &e) < 0x1.6a09e8p-1f) {
    --e;
  }
  // f = (1 + x) * 2^-e - 1 (Ng reduction).
  t = ldexpf(1.0f, -e) - 1.0f;
  z = ldexpf(x, -e);
  l = log_mantissa(z + t, hn);
  if (!e) {
    return l;
  }
  return (float)e * LN2_HI + (l + (float)e * LN2_LO);
}

// atan2(y, x): positive magnitudes, quadrant from negative_x.
static float vector_angle(Scaled *x, Scaled *y, _Bool negative_x)
{
  static int k;
  static uint32_t z;
  if (y->e > x->e || (y->e == x->e && y->m > x->m)) {
    k = y->e - x->e;
    z = vector_circular(y->m, x->m, k);
    // Quadrant reconstruction in Q30.
    z = rshift(z, k);
    if (negative_x) {
      return __ldexpf_ul(0x6487ed51UL + z, -30);
    }
    return __ldexpf_ul(0x6487ed51UL - z, -30);
  }
  k = x->e - y->e;
  z = vector_circular(x->m, y->m, k);
  if (!negative_x) {
    return __ldexpf_ul(z, -30 - k);
  }
  return __ldexpf_ul(0xc90fdaa2UL - rshift(z, k), -30);
}

float atan2f(float y, float x)
{
  static Scaled a, b;
  static float r;
  if (isnan(x) || isnan(y)) {
    return NAN;
  }
  if (y == 0.0f) {
    return copysignf(signbit(x) ? M_PI : 0.0f, y);
  }
  if (x == 0.0f) {
    return copysignf(M_PI_2, y);
  }
  if (isinf(y)) {
    if (isinf(x)) {
      r = signbit(x) ? 0x1.2d97c8p+1f : M_PI_4;
    } else {
      r = M_PI_2;
    }
    return copysignf(r, y);
  }
  if (isinf(x)) {
    return copysignf(signbit(x) ? M_PI : 0.0f, y);
  }
  coordinate(fabsf(x), &a);
  coordinate(fabsf(y), &b);
  return copysignf(vector_angle(&a, &b, signbit(x)), y);
}

float atanf(float x)
{
  if (fabsf(x) < 0x1p-13f) {
    return x;
  }
  return atan2f(x, 1.0f);
}

// Unit circle coordinates, without CORDIC gain.
static void unit_coordinates(float a, Scaled *s, Scaled *c)
{
  static signed char k;
  static uint32_t x, y;
  static int32_t d;

  coordinate(a, s);
  coordinate(sqrtf((1.0f - a) * (1.0f + a)), c);

  // Align the 26-bit coordinates to the cosine exponent.
  k = (30 - 26) + c->e - s->e;
  if (k < 0) {
    x = s->m << -k;
  } else {
    x = rshift(s->m, k);
  }
  y = c->m >> (30 - 26);
  // 1-x^2-y^2: the scaled unit term vanishes modulo 2^32.
  d = (int32_t)-(x * x + y * y);
  // Newton correction in Q30: (d/(2*y)) * 2^(30-26).
  c->m += d / (int32_t)(y >> (30 - 26 - 1));
  if (c->m >= ONE) {
    c->m = (c->m >> 1) + (c->m & 1);
    ++c->e;
  } else if (c->m < (ONE >> 1)) {
    c->m <<= 1;
    --c->e;
  }
}

float asinf(float x)
{
  static Scaled a, b;
  static float t;
  t = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (t > 1.0f) {
    return NAN;
  }
  if (t == 1.0f) {
    return copysignf(M_PI_2, x);
  }
  if (t < 0x1p-12f) {
    return x;
  }
  unit_coordinates(t, &a, &b);
  return copysignf(vector_angle(&b, &a, 0), x);
}

float acosf(float x)
{
  static Scaled a, b;
  static float t;
  t = fabsf(x);
  if (isnan(x)) {
    return x;
  }
  if (t > 1.0f) {
    return NAN;
  }
  if (t == 1.0f) {
    return signbit(x) ? M_PI : 0.0f;
  }
  if (t < 0x1p-12f) {
    return 0x1.920000p+0f + (0x1.fb5444p-12f - x);
  }
  unit_coordinates(t, &a, &b);
  return vector_angle(&a, &b, signbit(x));
}
