// checks long members and long locals reached through a local pointer
// every result is compared with the same work done on other plain variables

struct L {
  long a;
  long b;
  unsigned long u;
  char c;
  struct L *next;
  long arr[3];
};

struct L l1;
struct L l2;

long gl = 7;
unsigned long gu = 9;

long callee_a;
long callee_b;

void callee(long a, long b)
{
  callee_a = a;
  callee_b = b;
}

long ret_a(struct L *p)
{
  return p->a;
}

void init(struct L *p, long a, long b, unsigned long u)
{
  p->a = a;
  p->b = b;
  p->u = u;
  p->c = 1;
  p->arr[0] = 100;
  p->arr[1] = 200;
  p->arr[2] = 300;
}

int main(void)
{
  struct L *p = &l1;
  struct L *n = &l2;
  long x;
  long y;
  long z;
  unsigned long xu;
  int t;

  p->next = n;
  n->next = p;

  // reads and plain assignment
  init(p, 123456, -7890, 4000000);
  x = p->a;
  if (x != 123456) return 1;
  x = p->b;
  if (x != -7890) return 2;
  xu = p->u;
  if (xu != 4000000) return 3;
  x = p->arr[1];
  if (x != 200) return 4;
  if (ret_a(p) != 123456) return 5;
  p->a = gl;
  if (p->a != 7) return 6;
  p->b = -gl;
  if (p->b != -7) return 7;
  p->u = gu;
  if (p->u != 9) return 8;
  p->a = 0x12345678;
  if (p->a != 0x12345678) return 9;
  p->a = p->b;
  if (p->a != -7) return 10;
  p->arr[2] = p->a;
  if (p->arr[2] != -7) return 11;
  x = (p->a = 55);
  if (x != 55) return 12;

  // compound assignment
  init(p, 100000, 3, 80000);
  x = p->a; x += gl; p->a += gl;
  if (p->a != x) return 20;
  x = p->a; x -= gl; p->a -= gl;
  if (p->a != x) return 21;
  x = p->a; x *= gl; p->a *= gl;
  if (p->a != x) return 22;
  x = p->a; x /= gl; p->a /= gl;
  if (p->a != x) return 23;
  x = p->a; x %= gl; p->a %= gl;
  if (p->a != x) return 24;
  p->a = 0x12345678;
  x = p->a; x &= 0x0ff0ff; p->a &= 0x0ff0ff;
  if (p->a != x) return 25;
  x = p->a; x |= 0x10000; p->a |= 0x10000;
  if (p->a != x) return 26;
  x = p->a; x ^= 0x5a5a5a; p->a ^= 0x5a5a5a;
  if (p->a != x) return 27;
  p->a = 0x12345;
  x = p->a; x <<= 3; p->a <<= 3;
  if (p->a != x) return 28;
  x = p->a; x >>= 2; p->a >>= 2;
  if (p->a != x) return 29;
  x = p->a; x += p->b; p->a += p->b;
  if (p->a != x) return 30;
  x = p->a; x -= p->b; p->a -= p->b;
  if (p->a != x) return 31;
  x = p->a; x += 70000; p->a += 70000;
  if (p->a != x) return 32;
  x = p->a; x += 1; p->a += 1;
  if (p->a != x) return 33;
  x = p->a; x -= 1; p->a -= 1;
  if (p->a != x) return 34;
  x = p->a; x <<= 1; p->a <<= 1;
  if (p->a != x) return 35;
  x = p->a; x >>= 1; p->a >>= 1;
  if (p->a != x) return 36;
  xu = p->u; xu += gu; p->u += gu;
  if (p->u != xu) return 37;
  xu = p->u; xu >>= 3; p->u >>= 3;
  if (p->u != xu) return 38;
  p->a = 5;
  p->a += callee_a;
  if (p->a != 5 + callee_a) return 39;

  // increment and decrement
  init(p, 70000, 2, 3);
  x = p->a; x++; p->a++;
  if (p->a != x) return 40;
  x = p->a; x--; p->a--;
  if (p->a != x) return 41;
  x = p->a;
  y = p->a++;
  if (y != x || p->a != x + 1) return 42;
  x = p->a;
  y = ++p->a;
  if (y != x + 1 || p->a != x + 1) return 43;
  x = p->a;
  y = p->a--;
  if (y != x || p->a != x - 1) return 44;
  x = p->a;
  y = --p->a;
  if (y != x - 1 || p->a != x - 1) return 45;
  p->a = 65535;
  p->a++;
  if (p->a != 65536) return 46;
  p->a = 65536;
  p->a--;
  if (p->a != 65535) return 47;

  // conditions
  init(p, 100000, 50000, 3000000);
  if (p->a > p->b) t = 1; else t = 2;
  if (t != 1) return 60;
  if (p->a < p->b) t = 1; else t = 2;
  if (t != 2) return 61;
  if (p->a == 100000) t = 1; else t = 2;
  if (t != 1) return 62;
  if (p->a != 100000) t = 1; else t = 2;
  if (t != 2) return 63;
  if (p->b >= gl) t = 1; else t = 2;
  if (t != 1) return 64;
  if (p->b <= gl) t = 1; else t = 2;
  if (t != 2) return 65;
  if (p->u > 2000000) t = 1; else t = 2;
  if (t != 1) return 66;
  if (p->u < gu) t = 1; else t = 2;
  if (t != 2) return 67;
  p->a = 0;
  if (!p->a) t = 1; else t = 2;
  if (t != 1) return 68;
  if (p->a || p->b) t = 1; else t = 2;
  if (t != 1) return 69;
  if (p->a && p->b) t = 1; else t = 2;
  if (t != 2) return 70;
  t = p->b ? 5 : 6;
  if (t != 5) return 71;
  p->a = -5;
  if (p->a < 0) t = 1; else t = 2;
  if (t != 1) return 72;
  p->a = 3;
  t = 0;
  while (p->a > 0) {
    t++;
    p->a--;
  }
  if (t != 3) return 73;
  t = (p->b == 50000);
  if (t != 1) return 74;
  t = (p->b != 50000);
  if (t != 0) return 75;
  p->a = 0x10000;
  if (p->a) t = 1; else t = 2;
  if (t != 1) return 76;
  p->a = 0x10000;
  if (p->a == 0x10000) t = 1; else t = 2;
  if (t != 1) return 77;

  // function calls
  init(p, 1000000, -2000000, 5);
  callee(p->a, p->b);
  if (callee_a != 1000000 || callee_b != -2000000) return 90;
  callee(p->b, p->a + p->b);
  if (callee_a != -2000000 || callee_b != -1000000) return 91;
  callee(p->arr[1], p->u);
  if (callee_a != 200 || callee_b != 5) return 92;
  x = ret_a(p) + 1;
  if (x != 1000001) return 93;
  x = p->a + p->b;
  if (x != -1000000) return 94;
  x = p->a - p->b;
  if (x != 3000000) return 95;
  x = p->a * 2;
  if (x != 2000000) return 96;
  x = p->a & 0xffff;
  if (x != (1000000 & 0xffff)) return 97;

  // pointer chains
  init(p, 1, 2, 3);
  init(n, 11, 12, 13);
  x = p->next->a;
  if (x != 11) return 110;
  x = p->next->next->b;
  if (x != 2) return 111;
  p->next->a = 99;
  if (n->a != 99) return 112;
  p->next->a += gl;
  if (n->a != 106) return 113;
  p->next->next->b <<= 2;
  if (p->b != 8) return 114;
  p->next->b++;
  if (n->b != 13) return 115;
  if (p->next->a > p->a) t = 1; else t = 2;
  if (t != 1) return 116;
  callee(p->next->a, p->next->next->a);
  if (callee_a != 106 || callee_b != 1) return 117;
  x = p->next->arr[2];
  if (x != 300) return 118;

  // long locals
  x = 70000;
  y = 30000;
  z = x + y;
  if (z != 100000) return 130;
  z = x - y;
  if (z != 40000) return 131;
  x += y;
  if (x != 100000) return 132;
  x -= y;
  if (x != 70000) return 133;
  x &= y;
  if (x != (70000 & 30000)) return 134;
  x = 70000;
  if (x < y) t = 1; else t = 2;
  if (t != 2) return 135;
  if (x > y) t = 1; else t = 2;
  if (t != 1) return 136;
  if (x == y) t = 1; else t = 2;
  if (t != 2) return 137;
  if (x != y) t = 1; else t = 2;
  if (t != 1) return 138;
  z = x;
  z++;
  if (z != 70001) return 139;
  z = -x;
  if (z != -70000) return 140;
  z = x << 2;
  if (z != 280000) return 141;
  z = x >> 2;
  if (z != 17500) return 142;
  z = x | y;
  if (z != (70000 | 30000)) return 143;
  z = x ^ y;
  if (z != (70000 ^ 30000)) return 144;
  z = x * 3;
  if (z != 210000) return 145;

  return 0;
}
