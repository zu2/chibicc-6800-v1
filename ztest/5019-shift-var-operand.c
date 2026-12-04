// checks <<= and >>= by a variable count on char and int
// the lvalue is a global, a global member, or a member through a pointer

struct S { signed char c; unsigned char u; int v; unsigned w; };
struct S gs;
struct S *p;
signed char gc;
unsigned char gu;
int gi;
unsigned gw;
int n;
int r;

int main(void)
{
  p = &gs;

  gc = -127; n = 1;
  gc >>= n;
  if (gc != -64) return 1;
  gu = 0x81; n = 3;
  gu >>= n;
  if (gu != 0x10) return 2;
  gu = 0x41; n = 2;
  gu <<= n;
  if (gu != 0x04) return 3;
  gc = 5; n = 0;
  gc <<= n;
  if (gc != 5) return 4;
  gc = -128; n = 7;
  r = (gc >>= n);
  if (r != -1 || gc != -1) return 5;

  gi = -0x7e7f; n = 4;
  gi >>= n;
  if (gi != -0x07e8) return 10;
  gw = 0x8181; n = 15;
  gw >>= n;
  if (gw != 1) return 11;
  gw = 0x0081; n = 8;
  r = (gw <<= n);
  if (r != (int)0x8100 || gw != 0x8100) return 12;

  gs.v = -0x7e7f; n = 1;
  gs.v >>= n;
  if (gs.v != -0x3f40) return 20;
  gs.w = 0x8181; n = 2;
  gs.w >>= n;
  if (gs.w != 0x2060) return 21;
  gs.c = -127; n = 1;
  gs.c >>= n;
  if (gs.c != -64) return 22;
  gs.u = 0x41; n = 1;
  r = (gs.u <<= n);
  if (r != 0x82 || gs.u != 0x82) return 23;

  p->v = 0x2061; n = 2;
  p->v <<= n;
  if (gs.v != (int)0x8184) return 30;
  p->c = -2; n = 1;
  p->c >>= n;
  if (gs.c != -1) return 31;
  p->u = 0x81; n = 4;
  r = (p->u >>= n);
  if (r != 0x08 || gs.u != 0x08) return 32;

  return 0;
}
