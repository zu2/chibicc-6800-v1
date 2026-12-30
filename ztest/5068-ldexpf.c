#include <limits.h>
#include <math.h>
#include <stdio.h>

typedef struct {
  unsigned long input;
  int exp;
  unsigned long expected;
} LdexpfTestPattern;

static const LdexpfTestPattern patterns[] = {
    // Zero and exponent limits
    {0x00000000UL, 0, 0x00000000UL},
    {0x00000000UL, INT_MIN, 0x00000000UL},
    {0x00000000UL, INT_MAX, 0x00000000UL},
    {0x00000001UL, INT_MIN, 0x00000000UL},
    {0x00000001UL, INT_MAX, 0x7f800000UL},
    {0xffffffffUL, INT_MIN, 0x00000000UL},
    {0xffffffffUL, INT_MAX, 0x7f800000UL},
    // Normalization
    {0x00000001UL, 0, 0x3f800000UL},
    {0x00000001UL, 127, 0x7f000000UL},
    {0x00000080UL, -7, 0x3f800000UL},
    {0x00000100UL, -8, 0x3f800000UL},
    {0x00010000UL, -16, 0x3f800000UL},
    {0x01000000UL, -24, 0x3f800000UL},
    {0x40000000UL, -30, 0x3f800000UL},
    {0x80000000UL, -31, 0x3f800000UL},
    {0xffffffffUL, 0, 0x4f800000UL},
    {0x7fffffffUL, 0, 0x4f000000UL},
    // Normal rounding
    {0x01000000UL, 0, 0x4b800000UL},
    {0x01000001UL, 0, 0x4b800000UL},
    {0x01000002UL, 0, 0x4b800001UL},
    {0x01000003UL, 0, 0x4b800002UL},
    {0x01000005UL, 0, 0x4b800002UL},
    {0x01ffffffUL, 0, 0x4c000000UL},
    {0xffffff7fUL, 0, 0x4f7fffffUL},
    {0xffffff80UL, 0, 0x4f800000UL},
    {0xffffff81UL, 0, 0x4f800000UL},
    // Subnormal rounding
    {0x00000001UL, -151, 0x00000000UL},
    {0x00000001UL, -150, 0x00000000UL},
    {0x00000001UL, -149, 0x00000001UL},
    {0x00000003UL, -150, 0x00000002UL},
    {0x00000005UL, -150, 0x00000002UL},
    {0x01000000UL, -174, 0x00000000UL},
    {0x01000001UL, -174, 0x00000001UL},
    {0x01fffffdUL, -152, 0x00400000UL},
    {0x01fffffeUL, -152, 0x00400000UL},
    {0x01ffffffUL, -152, 0x00400000UL},
    {0x00fffffeUL, -150, 0x007fffffUL},
    {0x00ffffffUL, -150, 0x00800000UL},
    {0x01000000UL, -150, 0x00800000UL},
    {0x01fffffdUL, -151, 0x007fffffUL},
    {0x01fffffeUL, -151, 0x00800000UL},
    {0x01ffffffUL, -151, 0x00800000UL},
    // Overflow
    {0x00000001UL, 128, 0x7f800000UL},
    {0x7fffffbfUL, 97, 0x7f7fffffUL},
    {0x7fffffc0UL, 97, 0x7f800000UL},
    {0x7fffffc1UL, 97, 0x7f800000UL},
    {0xffffff7fUL, 96, 0x7f7fffffUL},
    {0xffffff80UL, 96, 0x7f800000UL},
    {0xffffff81UL, 96, 0x7f800000UL},
    {0xffffffffUL, 96, 0x7f800000UL},
    {0x80000000UL, 97, 0x7f800000UL},
};

static int check(float result, unsigned long expected)
{
  unsigned long bits = *(unsigned long *)&result;
  if (bits != expected) {
    printf("%08lx != %08lx FAIL\n", bits, expected);
    return 1;
  }
  return 0;
}

int main(void)
{
  int n_fail = 0;
  unsigned int n_test = 0;

  for (unsigned int i = 0; i < sizeof(patterns) / sizeof(patterns[0]); i++) {
    unsigned long x = patterns[i].input;
    int n = patterns[i].exp;
    unsigned long expected = patterns[i].expected;

    n_fail += check(__ldexpf_ul(x, n), expected);
    n_test++;
    if (x <= LONG_MAX) {
      n_fail += check(__ldexpf_l((long)x, n), expected);
      n_test++;
    }
    if (x && x <= 0x80000000UL) {
      long y = x == 0x80000000UL ? LONG_MIN : -(long)x;
      n_fail += check(__ldexpf_l(y, n), expected | 0x80000000UL);
      n_test++;
    }
  }

  printf("Total tests: %u, %d failed\n", n_test, n_fail);
  return n_fail != 0;
}
