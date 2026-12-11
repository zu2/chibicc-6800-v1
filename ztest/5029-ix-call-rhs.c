// checks members reached through a local pointer when the other operand is a call
// a call keeps the value out of the direct forms, so these use the general code
// every result is compared with the same work done on other plain variables

struct P {
  short a;
  short b;
};

struct M {
  char c;
  unsigned char uc;
  short i;
  unsigned short u;
  _Bool b;
  long l;
  struct P sub;
  struct M *next;
  char name[8];
  short arr[4];
};

struct M m1;
struct M m2;

char gc = 5;
short gs = 300;
long gl = 70000;
int gi = 2;

char rc(char x)
{
  return x;
}

short rs(short x)
{
  return x;
}

_Bool rb(_Bool x)
{
  return x;
}

long rl(long x)
{
  return x;
}

void init(struct M *p)
{
  p->c = 20;
  p->uc = 200;
  p->i = 1000;
  p->u = 40000;
  p->b = 1;
  p->l = 100000;
  p->sub.a = 11;
  p->sub.b = 22;
}

int main(void)
{
  struct M *p = &m1;
  struct M *n = &m2;
  char xc;
  unsigned char xuc;
  short xi;
  unsigned short xu;
  long xl;
  long yl;
  short y;
  int t;

  p->next = n;
  n->next = p;

  // assignment through a pointer chain
  init(p);
  init(n);
  p->next->c = gc;
  if (n->c != 5) return 1;
  p->next->c = rc(6);
  if (n->c != 6) return 2;
  p->next->i = gs;
  if (n->i != 300) return 3;
  p->next->i = rs(301);
  if (n->i != 301) return 4;
  p->next->next->c = rc(-3);
  if (p->c != -3) return 5;
  p->next->next->i = rs(-300);
  if (p->i != -300) return 6;

  // structure assignment
  init(p);
  init(n);
  n->sub.a = 5;
  n->sub.b = 6;
  p->sub = n->sub;
  if (p->sub.a != 5 || p->sub.b != 6) return 10;
  m1.sub.a = 1;
  m1.sub.b = 2;
  *(&p->sub) = *(&n->sub);
  if (m1.sub.a != 5 || m1.sub.b != 6) return 11;

  // compound assignment with a call
  init(p);
  xc = p->c; xc += rc(3); p->c += rc(3);
  if (p->c != xc) return 20;
  xc = p->c; xc -= rc(3); p->c -= rc(3);
  if (p->c != xc) return 21;
  xi = p->i; xi += rs(300); p->i += rs(300);
  if (p->i != xi) return 22;
  xi = p->i; xi -= rs(300); p->i -= rs(300);
  if (p->i != xi) return 23;
  xc = p->c; xc &= rc(0x1c); p->c &= rc(0x1c);
  if (p->c != xc) return 24;
  xc = p->c; xc |= rc(0x41); p->c |= rc(0x41);
  if (p->c != xc) return 25;
  xc = p->c; xc ^= rc(0x55); p->c ^= rc(0x55);
  if (p->c != xc) return 26;
  xi = p->i; xi &= rs(0x0ff0); p->i &= rs(0x0ff0);
  if (p->i != xi) return 27;
  xi = p->i; xi |= rs(0x1001); p->i |= rs(0x1001);
  if (p->i != xi) return 28;
  xi = p->i; xi ^= rs(0x5555); p->i ^= rs(0x5555);
  if (p->i != xi) return 29;
  xuc = p->uc; xuc += rc(50); p->uc += rc(50);
  if (p->uc != xuc) return 30;
  xu = p->u; xu -= rs(300); p->u -= rs(300);
  if (p->u != xu) return 31;
  p->b = 1;
  p->b &= rb(0);
  if (p->b != 0) return 32;
  p->b |= rb(1);
  if (p->b != 1) return 33;
  p->b ^= rb(1);
  if (p->b != 0) return 34;
  p->b ^= rb(1);
  if (p->b != 1) return 35;
  p->b &= rb(1);
  if (p->b != 1) return 36;
  p->b |= rb(0);
  if (p->b != 1) return 37;
  xl = p->l; xl -= 70000; p->l -= 70000;
  if (p->l != xl) return 38;
  xl = p->l; xl += 70000; p->l += 70000;
  if (p->l != xl) return 39;
  xl = p->l; xl -= gl; p->l -= gl;
  if (p->l != xl) return 40;
  xl = p->l; xl -= rl(5); p->l -= rl(5);
  if (p->l != xl) return 41;
  xl = p->l; xl *= rl(3); p->l *= rl(3);
  if (p->l != xl) return 42;

  // long operations with a call
  init(p);
  xl = p->l - rl(5);
  if (xl != 99995) return 50;
  xl = rl(5) - p->l;
  if (xl != -99995) return 51;
  xl = p->l * rl(3);
  if (xl != 300000) return 52;
  xl = rl(3) * p->l;
  if (xl != 300000) return 53;
  xl = p->l + rl(5);
  if (xl != 100005) return 54;
  t = (rl(5) < p->l);
  if (t != 1) return 55;
  t = (rl(5) > p->l);
  if (t != 0) return 56;
  t = (rl(100000) == p->l);
  if (t != 1) return 57;
  t = (rl(100000) != p->l);
  if (t != 0) return 58;
  t = (rl(100000) <= p->l);
  if (t != 1) return 59;
  t = (rl(100001) >= p->l);
  if (t != 1) return 60;
  t = (rl(5) & p->l);
  if (t != (5 & 100000)) return 61;

  // short expressions with a call
  init(p);
  y = rs(7) + p->c;
  if (y != 27) return 70;
  y = rs(7) - p->c;
  if (y != -13) return 71;
  y = p->c + rs(7);
  if (y != 27) return 72;
  y = p->c - rs(7);
  if (y != 13) return 73;
  y = rs(7) + p->i * 2;
  if (y != 2007) return 74;
  y = p->i * 2 + rs(7);
  if (y != 2007) return 75;
  y = rs(7) - p->i * 2;
  if (y != -1993) return 76;
  y = p->i * 2 - rs(7);
  if (y != 1993) return 77;
  y = rs(7) + p->uc * 2;
  if (y != 407) return 78;
  y = p->uc * 2 + rs(7);
  if (y != 407) return 79;
  y = rs(7) - p->uc * 2;
  if (y != -393) return 80;
  y = p->uc * 2 - rs(7);
  if (y != 393) return 81;
  p->c = -20;
  y = rs(7) + p->c;
  if (y != -13) return 82;
  y = p->c - rs(7);
  if (y != -27) return 83;

  // increment and decrement as a condition
  init(p);
  p->c = 1;
  if (++p->c) t = 1; else t = 2;
  if (t != 1 || p->c != 2) return 90;
  p->c = 1;
  if (--p->c) t = 1; else t = 2;
  if (t != 2 || p->c != 0) return 91;
  p->c = -1;
  if (++p->c) t = 1; else t = 2;
  if (t != 2 || p->c != 0) return 92;
  p->c = 3;
  t = 0;
  while (--p->c) t++;
  if (t != 2) return 93;
  p->c = -3;
  t = 0;
  while (++p->c) t++;
  if (t != 2) return 94;
  p->c = 1;
  if (!(++p->c)) t = 1; else t = 2;
  if (t != 2) return 95;
  p->c = -1;
  t = 0;
  if (++p->c || rs(0)) t = 1;
  if (t != 0) return 96;
  p->c = 0;
  if (--p->c || rs(0)) t = 1;
  if (t != 1) return 97;
  p->c = 4;
  t = 0;
  do {
    t++;
  } while (--p->c);
  if (t != 4) return 98;

  // long sign test and finite test as a condition
  init(p);
  p->l = -5;
  t = 0;
  if (p->l < 0 || rs(0)) t = 1;
  if (t != 1) return 100;
  p->l = 5;
  t = 0;
  if (p->l < 0 || rs(0)) t = 1;
  if (t != 0) return 101;
  p->l = 5;
  t = 0;
  if (p->l >= 0 || rs(0)) t = 1;
  if (t != 1) return 102;
  p->l = -5;
  t = 0;
  if (!(p->l >= 0)) t = 1;
  if (t != 1) return 103;
  p->l = 5;
  t = 0;
  if (!(p->l < 0)) t = 1;
  if (t != 1) return 104;
  p->l = -5;
  t = 0;
  while (p->l < 0) {
    t++;
    p->l += 1;
  }
  if (t != 5) return 105;

  // assignment to an element with a variable index
  init(p);
  p->name[gi] = gc;
  if (p->name[2] != 5) return 110;
  p->name[gi] = rc(9);
  if (p->name[2] != 9) return 111;
  p->arr[gi] = gs;
  if (p->arr[2] != 300) return 112;
  p->arr[gi] = rs(77);
  if (p->arr[2] != 77) return 113;
  p->arr[gi + 1] = rs(-5);
  if (p->arr[3] != -5) return 114;
  p->next->name[gi] = rc(8);
  if (n->name[2] != 8) return 115;
  p->next->arr[gi] = gs;
  if (n->arr[2] != 300) return 116;

  return 0;
}
