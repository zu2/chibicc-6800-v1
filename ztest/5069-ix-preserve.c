#define K 0x12345678UL

unsigned long add_xor(unsigned long x)
{
  return (x + K) ^ K;
}

unsigned long sub_xor(unsigned long x)
{
  return (x - K) ^ K;
}

unsigned long rsub_xor(unsigned long x)
{
  return (K - (x ^ 0x10203040UL)) ^ K;
}

unsigned long and_add(unsigned long x)
{
  return (x & K) + K;
}

unsigned long or_add(unsigned long x)
{
  return (x | K) + K;
}

unsigned long xor_add(unsigned long x)
{
  return (x ^ K) + K;
}

unsigned int u[2] = {0x8123, 0x4567};
int v[2] = {-1234, 12345};
float f[2] = {0.0f, 1.0f};
unsigned int *up = u;
int *sp = v;
float *fp = f;
int n = 3;
unsigned int usink;
int isink;
long target = 123456L;

unsigned int shift_l(void)
{
  usink = up[0] << n;
  return up[1];
}

unsigned int shift_u(void)
{
  usink = up[0] >> n;
  return up[1];
}

int shift_s(void)
{
  isink = sp[0] >> n;
  return sp[1];
}

int fzero(void)
{
  isink = fp[0] == 0.0f;
  return fp[1] != 0.0f;
}

int ffalse(void)
{
  if (fp[0] == 0.0f) {
    return fp[1] != 0.0f;
  }
  return -1;
}

int ftrue(void)
{
  return fp[0] != 0.0f || fp[1] != 0.0f;
}

void neg_twice(void)
{
  target = -target;
  target = -target;
}

int main(void)
{
  if (add_xor(0x21436587UL) != 0x2143ed87UL) return 1;
  if (sub_xor(0x21436587UL) != 0x1d3b5977UL) return 2;
  if (rsub_xor(0x21436587UL) != 0xf2e556c9UL) return 3;
  if (and_add(0x21436587UL) != 0x12349a78UL) return 4;
  if (or_add(0x21436587UL) != 0x45abce77UL) return 5;
  if (xor_add(0x21436587UL) != 0x45ab8a77UL) return 6;

  if (shift_l() != 0x4567 || usink != 0x0918) return 7;
  if (shift_u() != 0x4567 || usink != 0x1024) return 8;
  if (shift_s() != 12345 || isink != -155) return 9;

  if (fzero() != 1 || isink != 1) return 10;
  if (ffalse() != 1) return 11;
  if (ftrue() != 1) return 12;

  neg_twice();
  if (target != 123456L) return 13;

  n = 0;
  if (shift_l() != 0x4567 || usink != 0x8123) return 14;
  if (shift_u() != 0x4567 || usink != 0x8123) return 15;
  if (shift_s() != 12345 || isink != -1234) return 16;

  f[0] = 1.0f;
  if (fzero() != 1 || isink != 0) return 17;
  target = 0x10000L;
  neg_twice();
  if (target != 0x10000L) return 18;

  return 0;
}
