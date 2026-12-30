#include <math.h>
#include <stddef.h>
#include <stdio.h>

static const struct {
  float input;
  float expected;
} patterns[] = {
  {0x1.6905f4p+0f, 0x1.ed2b52p+0f},
  {0x1.62accep+3f, 0x1.fc8cdep+14f},
  {0x1.62e42ep+0f, 0x1.dffffcp+0f},
  {0x1.62e43p+0f, 0x1.ep+0f},
  {0x1.62e432p+0f, 0x1.e00004p+0f},
  {0x1.205964p+3f, 0x1.ffffdp+11f},
  {0x1.205966p+3f, 0x1.fffffp+11f},
  {0x1.205968p+3f, 0x1.000008p+12f},
  {0x1.601e66p+6f, 0x1.ffff38p+125f},
  {0x1.601e68p+6f, 0x1.00001cp+126f},
  {0x1.601e6ap+6f, 0x1.00009cp+126f},
  {0x1.62e42ep+6f, 0x1.ffff08p+126f},
  {0x1.62e43p+6f, 0x1.000004p+127f},
  {0x1.62e432p+6f, 0x1.000084p+127f},
  {0x1.65a9f6p+6f, 0x1.fffed8p+127f},
  {0x1.65a9f8p+6f, 0x1.ffffd8p+127f},
  {0x1.65a9fap+6f, INFINITY},
};

static int check(float input, float expected)
{
  float result = sinhf(input);
  if (result == expected) return 0;

  printf("%-12e %-12e %-12e FAIL\n", input, expected, result);
  return 1;
}

int main(void)
{
  int n_fail = 0;

  for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); i++) {
    n_fail += check(patterns[i].input, patterns[i].expected);
    n_fail += check(-patterns[i].input, -patterns[i].expected);
  }

  printf("Total tests: %u, %d failed\n",
         (unsigned)(2 * sizeof(patterns) / sizeof(patterns[0])), n_fail);
  return n_fail != 0;
}
