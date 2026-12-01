// checks x - y used as a condition, for int, unsigned, char, long
// x - y is zero only when x == y, also when unsigned subtraction wraps

int n, m;
unsigned u, v;
char c, d;
long x, y;
float f, g;
char buf[4];
char *p, *q;

int main(void)
{
  int k;

  n = 3; m = 3;
  if (n - m) return 1;
  n = 3; m = 4;
  if (!(n - m != 0)) return 2;
  n = -1; m = 1;
  if ((n - m) == 0) return 3;
  n = 5; m = 5;
  if ((n - m) != 0) return 4;

  u = 0; v = 0xFFFF;
  if (!(u - v)) return 10;
  u = 0x8000; v = 0x8000;
  if (u - v) return 11;

  c = -128; d = 127;
  if ((c - d) == 0) return 20;
  c = 7; d = 7;
  if (c - d) return 21;

  x = 0x10000L; y = 0;
  if ((x - y) == 0) return 30;
  x = 0x12345678L; y = 0x12345678L;
  if (x - y) return 31;

  f = 1.5f; g = 1.5f;
  if (f - g) return 40;
  p = buf + 2; q = buf;
  if ((p - q) == 0) return 41;

  n = 0; m = 3; k = 0;
  while (m - n) {
    n++;
    k++;
  }
  if (k != 3) return 50;
  n = 1; m = 1;
  if (n - m || k != 3) return 51;
  if (!(n - m == 0 && k == 3)) return 52;

  return 0;
}
