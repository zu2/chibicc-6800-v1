//
// check isnormal
//
#include <math.h>

float g;

int main(int argc, char **argv)
{
  if (isnormal(0.0f)) return 1;
  if (isnormal(-0.0f)) return 2;
  if (isnormal(0x1.0p-149f)) return 3;
  if (isnormal(-0x1.0p-149f)) return 4;
  if (isnormal(0x1.fffffcp-127f)) return 5;
  if (isnormal(-0x1.fffffcp-127f)) return 6;
  if (!isnormal(0x1.0p-126f)) return 7;
  if (!isnormal(-0x1.0p-126f)) return 8;
  if (!isnormal(0x1.fffffep+127f)) return 9;
  if (!isnormal(-0x1.fffffep+127f)) return 10;
  if (isnormal(INFINITY)) return 11;
  if (isnormal(-INFINITY)) return 12;
  if (isnormal(NAN)) return 13;
  if (isnormal(-NAN)) return 14;

  g = 0.0f;
  if (isnormal(g) != 0) return 21;
  if ((&isnormal)(g) != 0) return 22;

  g = -0.0f;
  if (isnormal(g) != 0) return 23;
  if ((&isnormal)(g) != 0) return 24;

  g = 0x1.0p-149f;
  if (isnormal(g) != 0) return 25;
  if ((&isnormal)(g) != 0) return 26;

  g = -0x1.0p-149f;
  if (isnormal(g) != 0) return 27;
  if ((&isnormal)(g) != 0) return 28;

  g = 0x1.fffffcp-127f;
  if (isnormal(g) != 0) return 29;
  if ((&isnormal)(g) != 0) return 30;

  g = -0x1.fffffcp-127f;
  if (isnormal(g) != 0) return 31;
  if ((&isnormal)(g) != 0) return 32;

  g = 0x1.0p-126f;
  if (isnormal(g) != 1) return 33;
  if ((&isnormal)(g) != 1) return 34;

  g = -0x1.0p-126f;
  if (isnormal(g) != 1) return 35;
  if ((&isnormal)(g) != 1) return 36;

  g = 0x1.fffffep+127f;
  if (isnormal(g) != 1) return 37;
  if ((&isnormal)(g) != 1) return 38;

  g = -0x1.fffffep+127f;
  if (isnormal(g) != 1) return 39;
  if ((&isnormal)(g) != 1) return 40;

  g = INFINITY;
  if (isnormal(g) != 0) return 41;
  if ((&isnormal)(g) != 0) return 42;

  g = -INFINITY;
  if (isnormal(g) != 0) return 43;
  if ((&isnormal)(g) != 0) return 44;

  g = NAN;
  if (isnormal(g) != 0) return 45;
  if ((&isnormal)(g) != 0) return 46;

  g = -NAN;
  if (isnormal(g) != 0) return 47;
  if ((&isnormal)(g) != 0) return 48;

  float f = 0x1.0p-149f;
  if (isnormal(f)) return 51;
  if (isnormal(f + f)) return 52;

  f = 0.0f;
  if (isnormal(f++)) return 53;
  if (f != 1.0f) return 54;
  if (!isnormal(f)) return 55;
  if (!isnormal(f + f)) return 56;

  f = INFINITY;
  if (isnormal(f)) return 57;
  if (isnormal(f + f)) return 58;

  return 0;
}
