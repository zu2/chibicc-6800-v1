// checks <<= and >>= on a global member, a global array element and a char
// these lvalues are written as _v+n, and the value of the shift is used too

struct S { signed char c; unsigned char u; int v; unsigned w; };
struct S gs;
struct S *p;
int ga[4];
signed char gc;
unsigned char gu;
int r;

int main(void)
{
  p = &gs;

  gs.v = -0x7e7f;
  gs.v >>= 1;
  if (gs.v != -0x3f40) return 1;
  gs.w = 0x8181;
  gs.w >>= 2;
  if (gs.w != 0x2060) return 2;
  gs.w = 0x40c1;
  gs.w <<= 1;
  if (gs.w != 0x8182) return 3;
  gs.w = 0x8181;
  gs.w >>= 3;
  if (gs.w != 0x1030) return 4;
  gs.v = -0x7e7f;
  r = (gs.v >>= 1);
  if (r != -0x3f40 || gs.v != -0x3f40) return 5;
  gs.w = 0x8181;
  gs.w >>= 0;
  if (gs.w != 0x8181) return 6;
  r = (gs.w >>= 0);
  if (r != (int)0x8181) return 7;

  ga[2] = -0x7e7f;
  ga[2] >>= 1;
  if (ga[2] != -0x3f40) return 10;
  ga[3] = 0x2061;
  ga[3] <<= 2;
  if (ga[3] != (int)0x8184) return 11;
  if (ga[1] != 0) return 12;

  gs.c = -127;
  gs.c >>= 1;
  if (gs.c != -64) return 20;
  gs.u = 0x41;
  gs.u <<= 2;
  if (gs.u != 0x04) return 21;

  gc = -127;
  r = (gc >>= 1);
  if (r != -64 || gc != -64) return 30;
  gu = 0x41;
  r = (gu <<= 1);
  if (r != 0x82 || gu != 0x82) return 31;
  gu = 0x80;
  if (gu <<= 1) return 32;
  gc = -2;
  if ((gc >>= 1) >= 0) return 33;
  gu = 0x81;
  r = (gu >>= 2);
  if (r != 0x20 || gu != 0x20) return 34;

  p->c = -127;
  r = (p->c >>= 1);
  if (r != -64 || gs.c != -64) return 40;
  p->u = 0x81;
  r = (p->u >>= 1);
  if (r != 0x40 || gs.u != 0x40) return 41;
  p->u = 0x80;
  if (p->u <<= 1) return 42;

  return 0;
}
