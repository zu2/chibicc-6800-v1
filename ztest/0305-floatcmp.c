//
//	float comparisons
//

#include <float.h>
#include <math.h>
#include "common.h"

// Test gen_jump_if_true() with do-while.
#define CHECK_TRUE_BRANCH(expr) ({       \
  int n = -1;                           \
  do { if (++n) break; } while (expr);  \
  n != (expr);                          \
})

enum { LT, EQ, GT, UNORDERED };

static int
cmpcheck(float a, float b, int expected)
{
  int r;
  int eq = expected == EQ;
  int ne = expected != EQ;
  int lt = expected == LT;
  int le = expected == LT || expected == EQ;
  int gt = expected == GT;
  int ge = expected == GT || expected == EQ;

  // Value
  r = a == b;
  if (r != eq) return 1;
  r = a != b;
  if (r != ne) return 2;
  r = a < b;
  if (r != lt) return 3;
  r = a <= b;
  if (r != le) return 4;
  r = a > b;
  if (r != gt) return 5;
  r = a >= b;
  if (r != ge) return 6;

  // if
  r = 0;
  if (a == b) r = 1;
  if (r != eq) return 11;
  r = 0;
  if (a != b) r = 1;
  if (r != ne) return 12;
  r = 0;
  if (a < b) r = 1;
  if (r != lt) return 13;
  r = 0;
  if (a <= b) r = 1;
  if (r != le) return 14;
  r = 0;
  if (a > b) r = 1;
  if (r != gt) return 15;
  r = 0;
  if (a >= b) r = 1;
  if (r != ge) return 16;

  if (CHECK_TRUE_BRANCH(a == b)) return 21;
  if (CHECK_TRUE_BRANCH(a != b)) return 22;
  if (CHECK_TRUE_BRANCH(a <  b)) return 23;
  if (CHECK_TRUE_BRANCH(a <= b)) return 24;
  if (CHECK_TRUE_BRANCH(a >  b)) return 25;
  if (CHECK_TRUE_BRANCH(a >= b)) return 26;

  return 0;
}

static int
cmpfail(int r, float a, float b)
{
  puthexf(a);
  putchar(' ');
  puthexf(b);
  putchar('\n');
  return r;
}

struct testcase {
  float a, b;
  int expected;
};

static const struct testcase cases[] = {
  {1.0f, 1.0f, EQ},
  {1.0f, 2.0f, LT},
  {2.0f, 1.0f, GT},
  {-1.0f, -2.0f, GT},
  {-2.0f, -1.0f, LT},
  {-1.0f, -1.0f, EQ},
  {-1.0f, 1.0f, LT},
  {1.0f, -1.0f, GT},

  // Differences in the lower bytes
  {1.0f, 1.5f, LT},
  {1.0f, 0x1.0002p0f, LT},
  {1.0f, 0x1.000002p0f, LT},

  // Zero and subnormal numbers
  {0.0f, -0.0f, EQ},
  {-0.0f, 0.0f, EQ},
  {0.0f, FLT_TRUE_MIN, LT},
  {0.0f, -FLT_TRUE_MIN, GT},
  {0x1.fffffcp-127f, FLT_MIN, LT},

  // Infinity
  {FLT_MAX, INFINITY, LT},
  {-INFINITY, -FLT_MAX, LT},
  {INFINITY, INFINITY, EQ},
  {-INFINITY, -INFINITY, EQ},

  // NaN
  {NAN, 1.0f, UNORDERED},
  {1.0f, NAN, UNORDERED},
  {-NAN, 1.0f, UNORDERED},
  {1.0f, -NAN, UNORDERED},
  {NAN, NAN, UNORDERED},
};

int main(void)
{
  float a;
  int r;

  for (int i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
    r = cmpcheck(cases[i].a, cases[i].b, cases[i].expected);
    if (r) return cmpfail(r, cases[i].a, cases[i].b);

    // Compare array elements directly (stack comparison)
    r = cases[i].a != cases[i].b;
    if (r != (cases[i].expected != EQ)) {
      return cmpfail(30, cases[i].a, cases[i].b);
    }
    r = 0;
    if (cases[i].a < cases[i].b) r = 1;
    if (r != (cases[i].expected == LT)) {
      return cmpfail(31, cases[i].a, cases[i].b);
    }
    if (CHECK_TRUE_BRANCH(cases[i].a != cases[i].b)) {
      return cmpfail(32, cases[i].a, cases[i].b);
    }
  }

  // Compare against zero
  a = 0.0f;
  r = a == 0.0f;
  if (r != 1) return 40;
  r = 0;
  if (a == 0.0f) r = 1;
  if (r != 1) return 41;
  if (CHECK_TRUE_BRANCH(a == 0.0f)) return 42;
  if (a != 0.0f) return 43;

  a = -0.0f;
  r = 0.0f == a;
  if (r != 1) return 44;
  r = a != 0.0f;
  if (r != 0) return 45;
  if (CHECK_TRUE_BRANCH(a != 0.0f)) return 46;

  a = FLT_TRUE_MIN;
  r = a == 0.0f;
  if (r != 0) return 47;
  if (a == 0.0f) return 48;
  if (CHECK_TRUE_BRANCH(a == 0.0f)) return 49;

  a = NAN;
  r = a != 0.0f;
  if (r != 1) return 50;
  r = 0;
  if (a != 0.0f) r = 1;
  if (r != 1) return 51;
  if (CHECK_TRUE_BRANCH(a != 0.0f)) return 52;
  if (a == 0.0f) return 53;

  // Compare against a constant
  a = 0.0f;
  r = a < 1.0f;
  if (r != 1) return 60;
  r = 1.0f < a;
  if (r != 0) return 61;
  if (CHECK_TRUE_BRANCH(1.0f < a)) return 62;

  a = 1.0f;
  if (a != 1.0f) return 63;
  r = 0;
  if (a == 1.0f) r = 1;
  if (r != 1) return 64;

  a = 2.0f;
  r = a < 1.0f;
  if (r != 0) return 65;
  r = 1.0f < a;
  if (r != 1) return 66;
  if (CHECK_TRUE_BRANCH(1.0f < a)) return 67;

  a = NAN;
  if (a == 1.0f) return 68;
  r = 1.0f < a;
  if (r != 0) return 69;
  if (CHECK_TRUE_BRANCH(1.0f < a)) return 70;

  // Compare a variable with itself
  a = 1.0f;
  if (!(a == a)) return 80;
  if (a != a) return 81;
  a = NAN;
  if (a == a) return 82;
  if (!(a != a)) return 83;

  // Constant expressions
  if (0.0f != -0.0f) return 90;
  if (NAN == NAN) return 91;
  if (!(NAN != NAN)) return 92;
  if (NAN < 1.0f) return 93;
  if (!(-INFINITY < -FLT_MAX)) return 94;

  return 0;
}
