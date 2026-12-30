#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
  float input;
  float expected;
} Log10fTestPattern;

static const Log10fTestPattern exact_patterns[] = {
    {0.0f, -INFINITY},
    {-0.0f, -INFINITY},
    {1.0f, 0.0f},
    {-1.0f, NAN},
    {-FLT_MIN, NAN},
    {INFINITY, INFINITY},
    {-INFINITY, NAN},
    {NAN, NAN},
};

static const Log10fTestPattern patterns[] = {
    {0x1p-149f, -0x1.66d3e8p+5f},
    {0x1.fffffcp-127f, -0x1.2f7030p+5f},
    {FLT_MIN, -0x1.2f7030p+5f},
    {0.1f, -1.0f},
    {0.5f, -0x1.344136p-2f},
    {0x1.7fffb6p-1f, -0x1.ffc11ap-4f},
    {0x1.fffffep-1f, -0x1.bcb7b2p-26f},
    {0x1.000002p+0f, 0x1.bcb7b0p-25f},
    {0x1.552e66p+0f, 0x1.fef4cep-4f},
    {0x1.69fffep+0f, 0x1.3428dep-3f},
    {0x1.6a0000p+0f, 0x1.3428e2p-3f},
    {0x1.6a0002p+0f, 0x1.3428e8p-3f},
    {2.0f, 0x1.344136p-2f},
    {10.0f, 1.0f},
    {100.0f, 2.0f},
    {FLT_MAX, 0x1.344136p+5f},
};

static int same_float(float a, float b)
{
  if (isnan(a) || isnan(b)) {
    return isnan(a) && isnan(b);
  }
  if (a != b) return 0;
  return a != 0.0f || signbit(a) == signbit(b);
}

static uint32_t ulp_diff(float a, float b)
{
  uint32_t ia = *(uint32_t *)&a;
  uint32_t ib = *(uint32_t *)&b;

  return ia > ib ? ia - ib : ib - ia;
}

int main(void)
{
  int n_fail = 0;

  for (size_t i = 0; i < sizeof(exact_patterns) / sizeof(exact_patterns[0]); i++) {
    float input = exact_patterns[i].input;
    float expected = exact_patterns[i].expected;
    float result = log10f(input);

    if (!same_float(result, expected)) {
      printf("%-12e %-12e %-12e FAIL\n", input, expected, result);
      n_fail++;
    }
  }

  for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); i++) {
    float input = patterns[i].input;
    float expected = patterns[i].expected;
    float result = log10f(input);
    uint32_t ulp = ulp_diff(result, expected);
    unsigned int tolerance = input == 0x1.7fffb6p-1f ? 1 : 2;

    if (!isfinite(result) || signbit(result) != signbit(expected) || ulp > tolerance) {
      printf("%-12e %-12e %-12e %-8lu FAIL\n", input, expected, result, ulp);
      n_fail++;
    }
  }

  printf("Total tests: %u, %d failed\n",
         (unsigned)(sizeof(exact_patterns) / sizeof(exact_patterns[0]) +
                    sizeof(patterns) / sizeof(patterns[0])), n_fail);
  return n_fail != 0;
}
