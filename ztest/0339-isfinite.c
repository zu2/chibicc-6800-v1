//
// check isfinite
//
#include <math.h>

float g;

int main(int argc, char **argv)
{
  if (!isfinite(0.0f)) return 1;
  if (!isfinite(-0.0f)) return 2;
  if (!isfinite(0x1.0p-149f)) return 3;
  if (!isfinite(-0x1.0p-149f)) return 4;
  if (!isfinite(0x1.fffffcp-127f)) return 5;
  if (!isfinite(-0x1.fffffcp-127f)) return 6;
  if (!isfinite(0x1.0p-126f)) return 7;
  if (!isfinite(-0x1.0p-126f)) return 8;
  if (!isfinite(0x1.fffffep+127f)) return 9;
  if (!isfinite(-0x1.fffffep+127f)) return 10;
  if (isfinite(INFINITY)) return 11;
  if (isfinite(-INFINITY)) return 12;
  if (isfinite(NAN)) return 13;
  if (isfinite(-NAN)) return 14;

  g = 0.0f;
  if (isfinite(g) != 1) return 21;
  if ((&isfinite)(g) != 1) return 22;

  g = -0.0f;
  if (isfinite(g) != 1) return 23;
  if ((&isfinite)(g) != 1) return 24;

  g = 0x1.0p-149f;
  if (isfinite(g) != 1) return 25;
  if ((&isfinite)(g) != 1) return 26;

  g = -0x1.0p-149f;
  if (isfinite(g) != 1) return 27;
  if ((&isfinite)(g) != 1) return 28;

  g = 0x1.fffffcp-127f;
  if (isfinite(g) != 1) return 29;
  if ((&isfinite)(g) != 1) return 30;

  g = -0x1.fffffcp-127f;
  if (isfinite(g) != 1) return 31;
  if ((&isfinite)(g) != 1) return 32;

  g = 0x1.0p-126f;
  if (isfinite(g) != 1) return 33;
  if ((&isfinite)(g) != 1) return 34;

  g = -0x1.0p-126f;
  if (isfinite(g) != 1) return 35;
  if ((&isfinite)(g) != 1) return 36;

  g = 0x1.fffffep+127f;
  if (isfinite(g) != 1) return 37;
  if ((&isfinite)(g) != 1) return 38;

  g = -0x1.fffffep+127f;
  if (isfinite(g) != 1) return 39;
  if ((&isfinite)(g) != 1) return 40;

  g = INFINITY;
  if (isfinite(g) != 0) return 41;
  if ((&isfinite)(g) != 0) return 42;

  g = -INFINITY;
  if (isfinite(g) != 0) return 43;
  if ((&isfinite)(g) != 0) return 44;

  g = NAN;
  if (isfinite(g) != 0) return 45;
  if ((&isfinite)(g) != 0) return 46;

  g = -NAN;
  if (isfinite(g) != 0) return 47;
  if ((&isfinite)(g) != 0) return 48;

  float f = 0x1.0p-149f;
  if (!isfinite(f)) return 51;
  if (!isfinite(f + f)) return 52;

  f = 0.0f;
  if (!isfinite(f++)) return 53;
  if (f != 1.0f) return 54;
  if (!isfinite(f)) return 55;
  if (!isfinite(f + f)) return 56;

  f = INFINITY;
  if (isfinite(f)) return 57;
  if (isfinite(f + f)) return 58;

  return 0;
}
