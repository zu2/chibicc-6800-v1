// checks int <<= and >>= by 0, 1, 2 and 3 on a global and on a member through a pointer
// values have bits that move across the byte edge, and a set top bit for the sign

struct S { int v; unsigned u; };
struct S s;
struct S *p;
int gi;
unsigned gu;
int r;
unsigned ru;

int main(void)
{
  p = &s;

  gi = -0x7e7f;
  gi >>= 1;
  if (gi != -0x3f40) return 1;
  gu = 0x8181;
  gu >>= 1;
  if (gu != 0x40c0) return 2;
  gi = 0x40c1;
  gi <<= 1;
  if (gi != (int)0x8182) return 3;
  gi = -0x7e7f;
  gi >>= 2;
  if (gi != -0x1fa0) return 4;
  gu = 0x8181;
  gu >>= 2;
  if (gu != 0x2060) return 5;
  gu = 0x2061;
  gu <<= 2;
  if (gu != 0x8184) return 6;
  gu = 0x8181;
  gu >>= 0;
  if (gu != 0x8181) return 7;
  gu = 0x8181;
  gu >>= 3;
  if (gu != 0x1030) return 8;

  gi = -0x7e7f;
  r = (gi >>= 1);
  if (r != -0x3f40 || gi != -0x3f40) return 10;
  gu = 0x40c1;
  ru = (gu <<= 1);
  if (ru != 0x8182 || gu != 0x8182) return 11;
  gu = 0x8181;
  ru = (gu >>= 2);
  if (ru != 0x2060 || gu != 0x2060) return 12;

  p->v = -0x7e7f;
  p->v >>= 1;
  if (s.v != -0x3f40) return 20;
  p->u = 0x8181;
  p->u >>= 1;
  if (s.u != 0x40c0) return 21;
  p->v = 0x40c1;
  p->v <<= 1;
  if (s.v != (int)0x8182) return 22;
  p->v = -0x7e7f;
  p->v >>= 2;
  if (s.v != -0x1fa0) return 23;
  p->u = 0x8181;
  p->u >>= 2;
  if (s.u != 0x2060) return 24;
  p->u = 0x2061;
  p->u <<= 2;
  if (s.u != 0x8184) return 25;
  p->u = 0x8181;
  p->u >>= 3;
  if (s.u != 0x1030) return 26;

  p->v = -0x7e7f;
  r = (p->v >>= 1);
  if (r != -0x3f40 || s.v != -0x3f40) return 30;
  p->u = 0x40c1;
  ru = (p->u <<= 1);
  if (ru != 0x8182 || s.u != 0x8182) return 31;
  p->u = 0x8181;
  ru = (p->u >>= 2);
  if (ru != 0x2060 || s.u != 0x2060) return 32;

  return 0;
}
