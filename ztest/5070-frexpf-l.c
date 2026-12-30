#include <limits.h>
#include <math.h>
#include <stdio.h>

static int check(unsigned long bits, long mant, int exp)
{
  float x = *(float *)&bits;
  int n = 12345;
  long m = __frexpf_l(x, &n);
  if (m != mant || n != exp) {
    printf("%08lx: %ld %d != %ld %d FAIL\n", bits, m, n, mant, exp);
    return 1;
  }
  if (exp != INT_MAX) {
    float y = __ldexpf_l(m, n);
    unsigned long result = *(unsigned long *)&y;
    unsigned long expected = mant ? bits : 0;
    if (result != expected) {
      printf("%08lx: %08lx != %08lx FAIL\n", bits, result, expected);
      return 1;
    }
  }
  return 0;
}

static int check_signs(unsigned long bits, long mant, int exp)
{
  return check(bits, mant, exp) + check(bits | 0x80000000UL, -mant, exp);
}

int main(void)
{
  int n_fail = 0;
  unsigned int n_test = 0;

  n_fail += check_signs(0, 0, 0);
  n_test += 2;

  // All normal exponents
  for (int e = 1; e < 255; e++) {
    unsigned long bits = (unsigned long)e << 23;
    n_fail += check_signs(bits, 0x800000L, e - 150);
    n_fail += check_signs(bits | 1, 0x800001L, e - 150);
    n_fail += check_signs(bits | 0x400001UL, 0xc00001L, e - 150);
    n_fail += check_signs(bits | 0x7fffffUL, 0xffffffL, e - 150);
    n_test += 8;
  }

  // All subnormal normalization shifts
  for (int i = 0; i < 23; i++) {
    n_fail += check_signs(1UL << i, 0x800000L, i - 172);
    n_test += 2;
  }
  n_fail += check_signs(0x00000003UL, 0xc00000L, -171);
  n_fail += check_signs(0x00010001UL, 0x800080L, -156);
  n_fail += check_signs(0x003fffffUL, 0xfffffcL, -151);
  n_fail += check_signs(0x00400001UL, 0x800002L, -150);
  n_fail += check_signs(0x007fffffUL, 0xfffffeL, -150);
  n_test += 10;

  n_fail += check_signs(0x7f800000UL, 0, INT_MAX);
  n_fail += check_signs(0x7f800001UL, 0, INT_MAX);
  n_fail += check_signs(0x7fc00000UL, 0, INT_MAX);
  n_fail += check_signs(0x7fffffffUL, 0, INT_MAX);
  n_test += 8;

  printf("Total tests: %u, %d failed\n", n_test, n_fail);
  return n_fail != 0;
}
