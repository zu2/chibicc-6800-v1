// checks 8-bit and 16-bit members read and written through a local pointer
// every result is compared with the same work done on plain local variables

struct S {
  char c;
  unsigned char uc;
  short i;
  unsigned short u;
  struct S *next;
  short a[4];
};

struct S s1;
struct S s2;
struct S s3;

short gk = 3;
unsigned short guk = 5;
char gc = 2;

short callee_i;
unsigned short callee_u;
char callee_c;

void callee(short i, unsigned short u, char c)
{
  callee_i = i;
  callee_u = u;
  callee_c = c;
}

short ret_i(struct S *p)
{
  return p->i;
}

unsigned short ret_u(struct S *p)
{
  return p->u;
}

char ret_c(struct S *p)
{
  return p->c;
}

void init(struct S *p, short i, unsigned short u, char c, unsigned char uc)
{
  p->i = i;
  p->u = u;
  p->c = c;
  p->uc = uc;
  p->a[0] = 10;
  p->a[1] = 20;
  p->a[2] = 30;
  p->a[3] = 40;
}

int main(void)
{
  struct S *p = &s1;
  struct S *n = &s2;
  short xi;
  unsigned short xu;
  char xc;
  unsigned char xuc;
  short y;
  unsigned short yu;
  char yc;

  p->next = n;
  n->next = &s3;
  s3.next = p;

  // reads
  init(p, -1234, 60000, -7, 200);
  y = p->i;
  if (y != -1234) return 1;
  yu = p->u;
  if (yu != 60000) return 2;
  yc = p->c;
  if (yc != -7) return 3;
  y = p->uc;
  if (y != 200) return 4;
  y = p->a[2];
  if (y != 30) return 5;
  y = p->a[gk];
  if (y != 40) return 6;
  if (ret_i(p) != -1234) return 7;
  if (ret_u(p) != 60000) return 8;
  if (ret_c(p) != -7) return 9;

  // plain assignment
  init(p, 1, 2, 3, 4);
  p->i = gk;
  if (p->i != 3) return 20;
  p->u = guk;
  if (p->u != 5) return 21;
  p->c = gc;
  if (p->c != 2) return 22;
  p->i = -300;
  if (p->i != -300) return 23;
  p->u = 65535;
  if (p->u != 65535) return 24;
  p->c = -128;
  if (p->c != -128) return 25;
  p->uc = 255;
  if (p->uc != 255) return 26;
  p->a[1] = gk;
  if (p->a[1] != 3) return 27;
  y = (p->i = 77);
  if (y != 77 || p->i != 77) return 28;
  yc = (p->c = 5);
  if (yc != 5 || p->c != 5) return 29;

  // compound assignment of 16-bit
  init(p, 1000, 40000, 100, 100);
  xi = p->i; xi += gk; p->i += gk;
  if (p->i != xi) return 40;
  xi = p->i; xi -= gk; p->i -= gk;
  if (p->i != xi) return 41;
  xi = p->i; xi *= gk; p->i *= gk;
  if (p->i != xi) return 42;
  xi = p->i; xi &= 0x0ff0; p->i &= 0x0ff0;
  if (p->i != xi) return 43;
  xi = p->i; xi |= gk; p->i |= gk;
  if (p->i != xi) return 44;
  xi = p->i; xi ^= 0x5a5a; p->i ^= 0x5a5a;
  if (p->i != xi) return 45;
  xi = p->i; xi /= gk; p->i /= gk;
  if (p->i != xi) return 46;
  xi = p->i; xi %= gk; p->i %= gk;
  if (p->i != xi) return 47;
  p->i = -1234;
  xi = p->i; xi <<= gk; p->i <<= gk;
  if (p->i != xi) return 48;
  p->i = -1234;
  xi = p->i; xi >>= gk; p->i >>= gk;
  if (p->i != xi) return 49;
  p->i = 1000;
  xi = p->i; xi += 1; p->i += 1;
  if (p->i != xi) return 50;
  xi = p->i; xi -= 1; p->i -= 1;
  if (p->i != xi) return 51;
  xi = p->i; xi <<= 1; p->i <<= 1;
  if (p->i != xi) return 52;
  xi = p->i; xi >>= 1; p->i >>= 1;
  if (p->i != xi) return 53;
  xi = p->i; xi += 300; p->i += 300;
  if (p->i != xi) return 54;
  xi = p->i; xi -= 300; p->i -= 300;
  if (p->i != xi) return 55;
  xi = p->i; xi *= 8; p->i *= 8;
  if (p->i != xi) return 56;
  xi = p->i; xi /= 8; p->i /= 8;
  if (p->i != xi) return 57;

  // compound assignment of unsigned 16-bit and 8-bit
  init(p, 1, 40000, 100, 100);
  xu = p->u; xu += guk; p->u += guk;
  if (p->u != xu) return 60;
  xu = p->u; xu -= 50000; p->u -= 50000;
  if (p->u != xu) return 61;
  xu = p->u; xu *= guk; p->u *= guk;
  if (p->u != xu) return 62;
  xu = p->u; xu /= guk; p->u /= guk;
  if (p->u != xu) return 63;
  xu = p->u; xu %= guk; p->u %= guk;
  if (p->u != xu) return 64;
  p->u = 0x8001;
  xu = p->u; xu >>= 1; p->u >>= 1;
  if (p->u != xu) return 65;
  p->u = 0x8001;
  xu = p->u; xu <<= 1; p->u <<= 1;
  if (p->u != xu) return 66;
  p->u = 0x8001;
  xu = p->u; xu >>= gk; p->u >>= gk;
  if (p->u != xu) return 67;
  xc = p->c; xc += gc; p->c += gc;
  if (p->c != xc) return 68;
  xc = p->c; xc -= 50; p->c -= 50;
  if (p->c != xc) return 69;
  xc = p->c; xc *= gc; p->c *= gc;
  if (p->c != xc) return 70;
  xc = p->c; xc ^= 0x55; p->c ^= 0x55;
  if (p->c != xc) return 71;
  xuc = p->uc; xuc += 200; p->uc += 200;
  if (p->uc != xuc) return 72;
  xuc = p->uc; xuc >>= 1; p->uc >>= 1;
  if (p->uc != xuc) return 73;
  xuc = p->uc; xuc <<= 1; p->uc <<= 1;
  if (p->uc != xuc) return 74;
  xuc = p->uc; xuc |= 0x81; p->uc |= 0x81;
  if (p->uc != xuc) return 75;
  xuc = p->uc; xuc &= 0x0f; p->uc &= 0x0f;
  if (p->uc != xuc) return 76;

  // increment and decrement
  init(p, 100, 200, 50, 60);
  xi = p->i; xi++; p->i++;
  if (p->i != xi) return 80;
  xi = p->i; xi--; p->i--;
  if (p->i != xi) return 81;
  xi = p->i;
  y = p->i++;
  if (y != xi || p->i != xi + 1) return 82;
  xi = p->i;
  y = ++p->i;
  if (y != xi + 1 || p->i != xi + 1) return 83;
  xi = p->i;
  y = p->i--;
  if (y != xi || p->i != xi - 1) return 84;
  xi = p->i;
  y = --p->i;
  if (y != xi - 1 || p->i != xi - 1) return 85;
  xc = p->c;
  yc = p->c++;
  if (yc != xc || p->c != xc + 1) return 86;
  xc = p->c;
  yc = --p->c;
  if (yc != xc - 1 || p->c != xc - 1) return 87;
  xu = p->u;
  yu = p->u++;
  if (yu != xu || p->u != xu + 1) return 88;
  p->u = 65535;
  p->u++;
  if (p->u != 0) return 89;
  p->uc = 255;
  p->uc++;
  if (p->uc != 0) return 90;

  // conditions
  init(p, 5, 6, 7, 8);
  if (p->i > gk) y = 1; else y = 2;
  if (y != 1) return 100;
  if (p->i < gk) y = 1; else y = 2;
  if (y != 2) return 101;
  if (p->u <= guk) y = 1; else y = 2;
  if (y != 2) return 102;
  if (p->u >= guk) y = 1; else y = 2;
  if (y != 1) return 103;
  if (p->c == gc) y = 1; else y = 2;
  if (y != 2) return 104;
  if (p->c != gc) y = 1; else y = 2;
  if (y != 1) return 105;
  p->c = 0;
  if (!p->c) y = 1; else y = 2;
  if (y != 1) return 106;
  p->i = 0;
  if (p->i || p->c) y = 1; else y = 2;
  if (y != 2) return 107;
  p->i = 1;
  if (p->i && !p->c) y = 1; else y = 2;
  if (y != 1) return 108;
  y = p->i ? 11 : 22;
  if (y != 11) return 109;
  y = (p->u == 6);
  if (y != 1) return 110;
  y = (p->i < gk);
  if (y != 1) return 111;
  p->uc = 200;
  if (p->uc > 100) y = 1; else y = 2;
  if (y != 1) return 112;
  p->u = 0x8000;
  if (p->u > 10) y = 1; else y = 2;
  if (y != 1) return 113;
  p->i = -5;
  if (p->i < 0) y = 1; else y = 2;
  if (y != 1) return 114;
  p->c = 3;
  y = 0;
  while (p->c--) y++;
  if (y != 3) return 115;
  p->i = 4;
  y = 0;
  while (p->i > 0) {
    y++;
    p->i--;
  }
  if (y != 4) return 116;
  y = 0;
  for (p->i = 0; p->i < 5; p->i++) y += 2;
  if (y != 10) return 117;

  // function calls
  init(p, 111, 222, 33, 44);
  callee(p->i, p->u, p->c);
  if (callee_i != 111 || callee_u != 222 || callee_c != 33) return 120;
  callee(p->c, p->i, p->uc);
  if (callee_i != 33 || callee_u != 111 || callee_c != 44) return 121;
  callee(p->a[1], p->i + gk, p->c + 1);
  if (callee_i != 20 || callee_u != 114 || callee_c != 34) return 122;
  y = ret_i(p) + ret_c(p);
  if (y != 144) return 123;

  // pointer chains
  init(p, 1, 2, 3, 4);
  init(n, 11, 12, 13, 14);
  init(&s3, 21, 22, 23, 24);
  y = p->next->i;
  if (y != 11) return 140;
  y = p->next->next->i;
  if (y != 21) return 141;
  y = p->next->next->next->i;
  if (y != 1) return 142;
  yc = p->next->c;
  if (yc != 13) return 143;
  p->next->i = 99;
  if (n->i != 99) return 144;
  p->next->next->c = 98;
  if (s3.c != 98) return 145;
  p->next->i += gk;
  if (n->i != 102) return 146;
  p->next->next->i <<= 1;
  if (s3.i != 42) return 147;
  p->next->c++;
  if (n->c != 14) return 148;
  y = p->next->a[2];
  if (y != 30) return 149;
  y = p->next->next->a[gk];
  if (y != 40) return 150;
  y = p->next->i + p->next->next->i;
  if (y != 144) return 151;
  callee(p->next->i, p->next->u, p->next->c);
  if (callee_i != 102 || callee_u != 12 || callee_c != 14) return 152;
  if (p->next->i > p->next->next->i) y = 1; else y = 2;
  if (y != 1) return 153;

  return 0;
}
