// checks copies between long and unsigned long, by assignment and by argument
// the values have the top bit set, so a lost or wrong byte shows up

struct S { int pad; unsigned long u; };

unsigned long gu = 0x89abcdefUL;
long gl = 0x12345678L;
unsigned long gu2;
long gl2;
struct S gs = { 7, 0x80000001UL };
int k;

long lsecond(long a, long b, long c)
{
  return b;
}

unsigned long usecond(unsigned long a, unsigned long b, unsigned long c)
{
  return b;
}

long local0(unsigned long v)
{
  unsigned long x;
  x = v + 1;
  k = 3;
  return lsecond(1L, x, 9L);
}

long member(struct S *p)
{
  k = 5;
  return lsecond(1L, p->u, 9L);
}

int main(void)
{
  gl2 = gu;
  if (gl2 != (long)0x89abcdefUL) return 1;
  gu2 = gl;
  if (gu2 != 0x12345678UL) return 2;
  gl2 = gs.u;
  if (gl2 != (long)0x80000001UL) return 3;

  if (lsecond(1L, gu, 9L) != (long)0x89abcdefUL) return 10;
  if (usecond(1UL, gl, 9UL) != 0x12345678UL) return 11;
  if (lsecond(1L, gs.u, 9L) != (long)0x80000001UL) return 12;
  if (local0(0x8000ffffUL) != (long)0x80010000UL) return 13;
  if (member(&gs) != (long)0x80000001UL) return 14;

  return 0;
}
