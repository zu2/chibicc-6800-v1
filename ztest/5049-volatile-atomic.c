// Intentional limitations of chibicc-6800.
// volatile is accepted but ignored. _Atomic is rejected.

volatile unsigned int x;

int main(void)
{
  volatile unsigned int *p = &x;
  volatile unsigned int *volatile q = p;

  x = 0x1234;
  if (*p != 0x1234) return 1;
  *q += 1;
  if (x != 0x1235) return 2;
  return 0;
}

#if 0
// volatile does not guarantee a full-width read.
// Only the low byte of x may be loaded here.
unsigned char low(void)
{
  return (unsigned char)x;
}
#endif

#if 0
// Each declaration must fail with "_Atomic is not supported".
_Atomic int a;
_Atomic(int) b;
#endif
