#include <math.h>
#include <stdint.h>

#define to_bits(x) (*(const uint32_t*)&(float){x})

int eq = 1.0f == 1.5f;
int ne = 1.0f != 1.5f;
int lt = 1.0f < 1.5f;
int le = 1.5f <= 1.0f;
int gt = 1.5f > 1.0f;
int ge = 1.0f >= 1.5f;

int value;
float selected = &value ? 1.0f : 2.0f;

int main(void)
{
  if (eq != 0) return 1;
  if (ne != 1) return 2;
  if (lt != 1) return 3;
  if (le != 0) return 4;
  if (gt != 1) return 5;
  if (ge != 0) return 6;

  if (1.0f == 1.5f) return 7;
  if (!(1.0f != 1.5f)) return 8;
  if (!(1.0f < 1.5f)) return 9;
  if (1.5f <= 1.0f) return 10;
  if (!(1.5f > 1.0f)) return 11;
  if (1.0f >= 1.5f) return 12;

  if (!(-0.5f < 0.0f)) return 13;
  if (!(1 < 1.5f)) return 14;
  if (!(1.5f > 1)) return 15;
  if (0.25f + 0.25f == 0.0f) return 16;

  value = 7;
  if ((0.5f ? value : 0) != 7) return 17;
  if ((-0.5f ? value : 0) != 7) return 18;
  if (selected != 1.0f) return 19;

  // Literal rounding
  {
    static int r = 2.9999999f == 3.0f;
    if (r != 1) return 20;
    r = 2.9999999f == 3.0f;
    if (r != 1) return 21;
    if (!(2.9999999f == 3.0f)) return 22;
  }

  // Conversions
  {
    static int r = (float)16777217L == 16777216.0f;
    if (r != 1) return 30;
    r = (float)16777217L == 16777216.0f;
    if (r != 1) return 31;
    if (!((float)16777217L == 16777216.0f)) return 32;
  }
  {
    static int r = (float)16777217UL == 16777216.0f;
    if (r != 1) return 33;
    r = (float)16777217UL == 16777216.0f;
    if (r != 1) return 34;
    if (!((float)16777217UL == 16777216.0f)) return 35;
  }
  {
    static unsigned long r = (unsigned long)2147483647.0f;
    if (r != 2147483648UL) return 36;
    r = (unsigned long)2147483647.0f;
    if (r != 2147483648UL) return 37;
    if (!((unsigned long)2147483647.0f == 2147483648UL)) return 38;
  }

  // Arithmetic
  {
    static int r = 0.1f + 0.2f == 0.3f;
    if (r != 1) return 40;
    r = 0.1f + 0.2f == 0.3f;
    if (r != 1) return 41;
    if (!(0.1f + 0.2f == 0.3f)) return 42;
  }
  {
    static int r = 1.0f + 0x1p-24f == 1.0f;
    if (r != 1) return 43;
    r = 1.0f + 0x1p-24f == 1.0f;
    if (r != 1) return 44;
    if (!(1.0f + 0x1p-24f == 1.0f)) return 45;
  }
  {
    static int r = 0x1.000002p0f + 0x1p-24f == 0x1.000004p0f;
    if (r != 1) return 46;
    r = 0x1.000002p0f + 0x1p-24f == 0x1.000004p0f;
    if (r != 1) return 47;
    if (!(0x1.000002p0f + 0x1p-24f == 0x1.000004p0f)) return 48;
  }
  {
    static int r = 1.0f - 0x1p-25f == 1.0f;
    if (r != 1) return 49;
    r = 1.0f - 0x1p-25f == 1.0f;
    if (r != 1) return 50;
    if (!(1.0f - 0x1p-25f == 1.0f)) return 51;
  }
  {
    static int r = 0.1f * 0.3f == 0x1.eb852p-6f;
    if (r != 1) return 52;
    r = 0.1f * 0.3f == 0x1.eb852p-6f;
    if (r != 1) return 53;
    if (!(0.1f * 0.3f == 0x1.eb852p-6f)) return 54;
  }
  {
    static int r = 1.0f / 3.0f == 0x1.555556p-2f;
    if (r != 1) return 55;
    r = 1.0f / 3.0f == 0x1.555556p-2f;
    if (r != 1) return 56;
    if (!(1.0f / 3.0f == 0x1.555556p-2f)) return 57;
  }
  {
    static int r = (16777216.0f + 1.0f) - 16777216.0f == 0.0f;
    if (r != 1) return 58;
    r = (16777216.0f + 1.0f) - 16777216.0f == 0.0f;
    if (r != 1) return 59;
    if (!((16777216.0f + 1.0f) - 16777216.0f == 0.0f)) return 60;
  }
  {
    static int r = 2.9999999f / 3.0f == 1.0f;
    if (r != 1) return 61;
    r = 2.9999999f / 3.0f == 1.0f;
    if (r != 1) return 62;
    if (!(2.9999999f / 3.0f == 1.0f)) return 63;
  }

  // Underflow and overflow
  {
    static int r = 0x1p-126f * 0x1p-24f == 0.0f;
    if (r != 1) return 70;
    r = 0x1p-126f * 0x1p-24f == 0.0f;
    if (r != 1) return 71;
    if (!(0x1p-126f * 0x1p-24f == 0.0f)) return 72;
  }
  {
    static int r = 0x1p-126f * 0x1.8p-24f == 0x1p-149f;
    if (r != 1) return 73;
    r = 0x1p-126f * 0x1.8p-24f == 0x1p-149f;
    if (r != 1) return 74;
    if (!(0x1p-126f * 0x1.8p-24f == 0x1p-149f)) return 75;
  }
  {
    static int r = 0x1.fffffep127f * 2.0f == 1.0f / 0.0f;
    if (r != 1) return 76;
    r = 0x1.fffffep127f * 2.0f == 1.0f / 0.0f;
    if (r != 1) return 77;
    if (!(0x1.fffffep127f * 2.0f == 1.0f / 0.0f)) return 78;
  }

  // Boolean and conditional expressions
  {
    static int r = !(0x1p-126f * 0x1p-24f);
    if (r != 1) return 80;
    r = !(0x1p-126f * 0x1p-24f);
    if (r != 1) return 81;
    if (0x1p-126f * 0x1p-24f) return 82;
  }
  {
    static _Bool r = 0x1p-126f * 0x1p-24f;
    if (r) return 83;
    r = 0x1p-126f * 0x1p-24f;
    if (r) return 84;
    if ((_Bool)(0x1p-126f * 0x1p-24f)) return 85;
  }
  {
    static int r = 0x1p-150f ? 1 : 2;
    if (r != 2) return 86;
    r = 0x1p-150f ? 1 : 2;
    if (r != 2) return 87;
    if (!((0x1p-150f ? 1 : 2) == 2)) return 88;
  }

  // Float object representation
  {
    static float r = 0.1f * 0.3f;
    if (to_bits(r) != 0x3cf5c290UL) return 90;
    r = 0.1f * 0.3f;
    if (to_bits(r) != 0x3cf5c290UL) return 91;
  }
  {
    static float r = 2.9999999f / 3.0f;
    if (to_bits(r) != 0x3f800000UL) return 92;
    r = 2.9999999f / 3.0f;
    if (to_bits(r) != 0x3f800000UL) return 93;
  }

  // Classification
  {
    int r = isinf(0x1.fffffep127f * 2.0f);
    if (!r) return 100;
    if (!isinf(0x1.fffffep127f * 2.0f)) return 101;
  }
  {
    int r = isfinite(0x1.fffffep127f * 2.0f);
    if (r) return 102;
    if (isfinite(0x1.fffffep127f * 2.0f)) return 103;
  }
  {
    int r = isnan((0x1.fffffep127f * 2.0f) - (0x1.fffffep127f * 2.0f));
    if (!r) return 104;
    if (!isnan((0x1.fffffep127f * 2.0f) - (0x1.fffffep127f * 2.0f))) return 105;
  }
  // Special-value results
  {
    static float r = 0x1p-126f / 2.0f;
    if (to_bits(r) != 0x00400000UL) return 110;
    r = 0x1p-126f / 2.0f;
    if (to_bits(r) != 0x00400000UL) return 111;
  }
  {
    static float r = 0x1.fffffep127f * 2.0f;
    if (to_bits(r) != 0x7f800000UL) return 112;
    r = 0x1.fffffep127f * 2.0f;
    if (to_bits(r) != 0x7f800000UL) return 113;
  }
  {
    static float r = 0.0f / 0.0f;
    if ((to_bits(r) & 0x7fffffffUL) <= 0x7f800000UL) return 114;
    r = 0.0f / 0.0f;
    if ((to_bits(r) & 0x7fffffffUL) <= 0x7f800000UL) return 115;
  }
  {
    static float r = 1.0f / 0.0f;
    if (to_bits(r) != 0x7f800000UL) return 116;
    r = 1.0f / 0.0f;
    if (to_bits(r) != 0x7f800000UL) return 117;
  }
  {
    static float r = -1.0f / 0.0f;
    if (to_bits(r) != 0xff800000UL) return 118;
    r = -1.0f / 0.0f;
    if (to_bits(r) != 0xff800000UL) return 119;
  }

  return 0;
}
