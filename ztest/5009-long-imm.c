// checks long operations with a constant operand
// the constant comes from a label, and IX points at the constant

long g;
long *p;
long arr[2];
unsigned long ug;

long ret(long x) { return x; }

int main(void)
{
  long x;

  g = 0x12345678L;
  if ((g & 0x00ff00ffL) != 0x00340078L) return 1;
  if ((g | 0x0f0000f0L) != 0x1f3456f8L) return 2;
  if ((g ^ 0xffffffffL) != (long)0xedcba987L) return 3;
  if ((g + 0x00010001L) != 0x12355679L) return 4;
  if ((g - 0x00010001L) != 0x12335677L) return 5;
  ug = 0xffffffffUL;
  if (ug + 0x00000001UL != 0) return 6;
  if (ug - 0xffffffffUL != 0) return 7;

  x = ret(0x7ffffffeL);
  if ((x + 0x00000001L) != 0x7fffffffL) return 10;
  if ((x & 0x80000000L) != 0) return 11;
  if ((x ^ 0x0000ffffL) != 0x7fff0001L) return 12;
  if ((x | 0x80000000L) != -2L) return 13;
  if ((x - 0x00010000L) != 0x7ffefffeL) return 14;

  arr[1] = 0x00010000L;
  p = &arr[1];
  if (100000L - *p != 34464L) return 20;
  if (0x80000000L - ret(1) != 0x7fffffffL) return 21;
  if (0L - ret(0x00010000L) != -0x00010000L) return 22;

  g = 0x00010000L;
  if (g != 65536L) return 30;
  g = (long)0xfffeffffL;
  if (g != -65537L) return 31;
  g = 0x00000001L;
  if (g != 1L) return 32;

  arr[0] = 0x0000ffffL;
  p = &arr[0];
  if ((*p)++ != 0x0000ffffL) return 40;
  if (*p != 0x00010000L) return 41;
  if ((*p)-- != 0x00010000L) return 42;
  if (*p != 0x0000ffffL) return 43;
  if (++(*p) != 0x00010000L) return 44;
  if (--(*p) != 0x0000ffffL) return 45;
  arr[0] = -1L;
  if (++(*p) != 0) return 46;
  if (--(*p) != -1L) return 47;
  (*p)++;
  if (*p != 0) return 48;
  --(*p);
  if (*p != -1L) return 49;

  return 0;
}
