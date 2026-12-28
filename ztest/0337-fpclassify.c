//
// check fpclassify
//
#include <math.h>

union {
  unsigned long u;
  float f;
} g;

int main(int argc, char **argv)
{
  if (fpclassify(0.0f) != FP_ZERO) return 1;
  if (fpclassify(-0.0f) != FP_ZERO) return 2;
  if (fpclassify(0x1.0p-149f) != FP_SUBNORMAL) return 3;
  if (fpclassify(-0x1.0p-149f) != FP_SUBNORMAL) return 4;
  if (fpclassify(0x1.fffffcp-127f) != FP_SUBNORMAL) return 5;
  if (fpclassify(-0x1.fffffcp-127f) != FP_SUBNORMAL) return 6;
  if (fpclassify(0x1.0p-126f) != FP_NORMAL) return 7;
  if (fpclassify(-0x1.0p-126f) != FP_NORMAL) return 8;
  if (fpclassify(0x1.fffffep+127f) != FP_NORMAL) return 9;
  if (fpclassify(-0x1.fffffep+127f) != FP_NORMAL) return 10;
  if (fpclassify(INFINITY) != FP_INFINITE) return 11;
  if (fpclassify(-INFINITY) != FP_INFINITE) return 12;
  if (fpclassify(NAN) != FP_NAN) return 13;
  if (fpclassify(-NAN) != FP_NAN) return 14;

  g.u = 0x00000000UL;
  if (fpclassify(g.f) != FP_ZERO) return 21;
  if ((&fpclassify)(g.f) != FP_ZERO) return 22;

  g.u = 0x80000000UL;
  if (fpclassify(g.f) != FP_ZERO) return 23;
  if ((&fpclassify)(g.f) != FP_ZERO) return 24;

  g.u = 0x00000001UL;
  if (fpclassify(g.f) != FP_SUBNORMAL) return 25;
  if ((&fpclassify)(g.f) != FP_SUBNORMAL) return 26;

  g.u = 0x00000100UL;
  if (fpclassify(g.f) != FP_SUBNORMAL) return 27;
  if ((&fpclassify)(g.f) != FP_SUBNORMAL) return 28;

  g.u = 0x00010000UL;
  if (fpclassify(g.f) != FP_SUBNORMAL) return 29;
  if ((&fpclassify)(g.f) != FP_SUBNORMAL) return 30;

  g.u = 0x807fffffUL;
  if (fpclassify(g.f) != FP_SUBNORMAL) return 31;
  if ((&fpclassify)(g.f) != FP_SUBNORMAL) return 32;

  g.u = 0x00800000UL;
  if (fpclassify(g.f) != FP_NORMAL) return 33;
  if ((&fpclassify)(g.f) != FP_NORMAL) return 34;

  g.u = 0xff7fffffUL;
  if (fpclassify(g.f) != FP_NORMAL) return 35;
  if ((&fpclassify)(g.f) != FP_NORMAL) return 36;

  g.u = 0x7f800000UL;
  if (fpclassify(g.f) != FP_INFINITE) return 37;
  if ((&fpclassify)(g.f) != FP_INFINITE) return 38;

  g.u = 0xff800000UL;
  if (fpclassify(g.f) != FP_INFINITE) return 39;
  if ((&fpclassify)(g.f) != FP_INFINITE) return 40;

  g.u = 0x7f800001UL;
  if (fpclassify(g.f) != FP_NAN) return 41;
  if ((&fpclassify)(g.f) != FP_NAN) return 42;

  g.u = 0x7f800100UL;
  if (fpclassify(g.f) != FP_NAN) return 43;
  if ((&fpclassify)(g.f) != FP_NAN) return 44;

  g.u = 0x7f810000UL;
  if (fpclassify(g.f) != FP_NAN) return 45;
  if ((&fpclassify)(g.f) != FP_NAN) return 46;

  g.u = 0xffc00000UL;
  if (fpclassify(g.f) != FP_NAN) return 47;
  if ((&fpclassify)(g.f) != FP_NAN) return 48;

  float f = 0x1.0p-149f;
  if (fpclassify(f) != FP_SUBNORMAL) return 51;
  if (fpclassify(f + f) != FP_SUBNORMAL) return 52;

  f = 0.0f;
  if (fpclassify(f++) != FP_ZERO) return 53;
  if (f != 1.0f) return 54;
  if (fpclassify(f) != FP_NORMAL) return 55;

  return 0;
}
