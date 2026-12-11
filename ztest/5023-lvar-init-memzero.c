// checks local initializers: every element must be right, even when the clear or a 0 store is left out
// (bytes of a union outside the initialized member are not checked)

struct P { int x, y; };
struct S3 { int a, b, c; };
struct Q { char n[4]; int v; };
struct R { int n; int a[3]; };
struct T { struct P p; int z; };
struct B { int a : 3; int b : 5; };
union U { int i; long l; };
struct W { int k; union U u; };

struct P gp = {3, 4};
void *keep;

void sink(void *p) { keep = p; }

// fill the stack with 0x5a so that a missing clear shows up
void dirty(void)
{
  char buf[96];
  int i;
  for (i = 0; i < 96; i++)
    buf[i] = 0x5a;
  sink(buf);
}

int f1(void)
{
  int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
  sink(a);
  if (a[0][0] != 1 || a[0][1] != 2 || a[0][2] != 3) return 1;
  if (a[1][0] != 4 || a[1][1] != 5 || a[1][2] != 6) return 2;
  return 0;
}

int f2(void)
{
  int a[2][3] = {{1, 2}, {4}};
  sink(a);
  if (a[0][0] != 1 || a[0][1] != 2) return 3;
  if (a[0][2] != 0) return 4;
  if (a[1][0] != 4 || a[1][1] != 0 || a[1][2] != 0) return 5;
  return 0;
}

int f3(void)
{
  int a[2][3] = {0};
  sink(a);
  if (a[0][0] || a[0][1] || a[0][2]) return 6;
  if (a[1][0] || a[1][1] || a[1][2]) return 7;
  return 0;
}

int f4(void)
{
  int a[2][3] = {{0}};
  sink(a);
  if (a[0][0] || a[0][1] || a[0][2]) return 8;
  if (a[1][0] || a[1][1] || a[1][2]) return 9;
  return 0;
}

int f10(void)
{
  struct P p = {1, 2};
  sink(&p);
  if (p.x != 1 || p.y != 2) return 10;
  return 0;
}

int f11(void)
{
  struct P a[3] = {{1, 2}, {3}};
  sink(a);
  if (a[0].x != 1 || a[0].y != 2 || a[1].x != 3) return 11;
  if (a[1].y != 0) return 12;
  if (a[2].x != 0 || a[2].y != 0) return 13;
  return 0;
}

int f12(void)
{
  struct P a[2] = {{1, 2}, {3, 4}};
  sink(a);
  if (a[0].x != 1 || a[0].y != 2 || a[1].x != 3 || a[1].y != 4) return 14;
  return 0;
}

int f13(void)
{
  struct R r = {1, {2}};
  sink(&r);
  if (r.n != 1 || r.a[0] != 2) return 15;
  if (r.a[1] != 0 || r.a[2] != 0) return 16;
  return 0;
}

int f14(void)
{
  struct R r = {1, {2, 3, 4}};
  sink(&r);
  if (r.n != 1 || r.a[0] != 2 || r.a[1] != 3 || r.a[2] != 4) return 17;
  return 0;
}

int f15(void)
{
  struct T t = {{1, 2}, 3};
  struct T u = {{1}, 3};
  sink(&t);
  sink(&u);
  if (t.p.x != 1 || t.p.y != 2 || t.z != 3) return 18;
  if (u.p.x != 1 || u.p.y != 0 || u.z != 3) return 19;
  return 0;
}

int f20(void)
{
  char s[2][4] = {"abc", "def"};
  sink(s);
  if (s[0][0] != 'a' || s[0][1] != 'b' || s[0][2] != 'c' || s[0][3] != 0) return 20;
  if (s[1][0] != 'd' || s[1][1] != 'e' || s[1][2] != 'f' || s[1][3] != 0) return 21;
  return 0;
}

int f21(void)
{
  char s[2][4] = {"abc", "de"};
  sink(s);
  if (s[0][3] != 0) return 22;
  if (s[1][0] != 'd' || s[1][1] != 'e') return 23;
  if (s[1][2] != 0 || s[1][3] != 0) return 24;
  return 0;
}

int f22(void)
{
  struct Q q = {"ab", 5};
  sink(&q);
  if (q.n[0] != 'a' || q.n[1] != 'b' || q.v != 5) return 25;
  if (q.n[2] != 0 || q.n[3] != 0) return 26;
  return 0;
}

int f23(void)
{
  char s[8] = "abc";
  sink(s);
  if (s[0] != 'a' || s[2] != 'c' || s[3] != 0) return 27;
  if (s[4] != 0 || s[5] != 0 || s[6] != 0 || s[7] != 0) return 28;
  return 0;
}

int f30(void)
{
  union U u = {1};
  struct W w = {7, {9}};
  sink(&u);
  sink(&w);
  if (u.i != 1) return 30;
  if (w.k != 7 || w.u.i != 9) return 31;
  return 0;
}

int f31(void)
{
  struct P p = gp;
  struct P q = *(struct P *)&gp;
  sink(&p);
  sink(&q);
  if (p.x != 3 || p.y != 4) return 32;
  if (q.x != 3 || q.y != 4) return 33;
  return 0;
}

int f32(void)
{
  struct B b = {1, 2};
  struct B c = {3};
  sink(&b);
  sink(&c);
  if (b.a != 1 || b.b != 2) return 34;
  if (c.a != 3 || c.b != 0) return 35;
  return 0;
}

int f40(void)
{
  int a[4] = {[1] = 5, [3] = 7};
  struct S3 s = {.c = 5};
  struct P p = {.y = 2, .x = 1};
  sink(a);
  sink(&s);
  sink(&p);
  if (a[0] != 0 || a[1] != 5 || a[2] != 0 || a[3] != 7) return 40;
  if (s.a != 0 || s.b != 0 || s.c != 5) return 41;
  if (p.x != 1 || p.y != 2) return 42;
  return 0;
}

int f41(void)
{
  int a[8] = {0};
  struct S3 s = {0};
  int b[4] = {1, 0, 2};
  sink(a);
  sink(&s);
  sink(b);
  if (a[0] || a[1] || a[2] || a[3] || a[4] || a[5] || a[6] || a[7]) return 43;
  if (s.a || s.b || s.c) return 44;
  if (b[0] != 1 || b[1] != 0 || b[2] != 2 || b[3] != 0) return 45;
  return 0;
}

int f42(void)
{
  long a[2] = {1, 2};
  long b[2] = {1};
  sink(a);
  sink(b);
  if (a[0] != 1 || a[1] != 2) return 46;
  if (b[0] != 1 || b[1] != 0) return 47;
  return 0;
}

struct M { char *p; int n; long l; float f; char c; _Bool b; };

int f50(void)
{
  struct M m = {0};
  sink(&m);
  if (m.p || m.n || m.l || m.f != 0 || m.c || m.b) return 50;
  return 0;
}

int f51(void)
{
  // all members are given, so nothing is cleared and each 0 must be written
  struct M m = {0, 0, 0, 0, 0, 0};
  int a[4] = {0, 0, 0, 0};
  char *q[2] = {(char *)0, (char *)0};
  sink(&m);
  sink(a);
  sink(q);
  if (m.p || m.n || m.l || m.f != 0 || m.c || m.b) return 51;
  if (a[0] || a[1] || a[2] || a[3]) return 52;
  if (q[0] || q[1]) return 53;
  return 0;
}

int f52(void)
{
  int a[4] = {1, 0, 2};
  int b[4] = {1 - 1, 5};
  int c[4] = {[2] = 0};
  char *q[3] = {(char *)0, "x"};
  float f[3] = {0, 1};
  _Bool t[2] = {0};
  sink(a);
  sink(b);
  sink(c);
  sink(q);
  sink(f);
  sink(t);
  if (a[0] != 1 || a[1] != 0 || a[2] != 2 || a[3] != 0) return 54;
  if (b[0] != 0 || b[1] != 5 || b[2] != 0 || b[3] != 0) return 55;
  if (c[0] || c[1] || c[2] || c[3]) return 56;
  if (q[0] || q[1] == 0 || q[2]) return 57;
  if (f[0] != 0 || f[1] != 1 || f[2] != 0) return 58;
  if (t[0] || t[1]) return 59;
  return 0;
}

int f53(void)
{
  struct P a[2] = {{0, 0}, {0, 0}};
  struct T t = {{0, 0}, 0};
  struct T u = {{0}, 0};
  sink(a);
  sink(&t);
  sink(&u);
  if (a[0].x || a[0].y || a[1].x || a[1].y) return 60;
  if (t.p.x || t.p.y || t.z) return 61;
  if (u.p.x || u.p.y || u.z) return 62;
  return 0;
}

int g;

int f54(void)
{
  // the comma expression is not a constant, so its side effect stays
  int a[2] = {(g = 1, 0)};
  sink(a);
  if (g != 1) return 63;
  if (a[0] || a[1]) return 64;
  return 0;
}

int main(void)
{
  int r;

  dirty(); r = f1();  if (r) return r;
  dirty(); r = f2();  if (r) return r;
  dirty(); r = f3();  if (r) return r;
  dirty(); r = f4();  if (r) return r;

  dirty(); r = f10(); if (r) return r;
  dirty(); r = f11(); if (r) return r;
  dirty(); r = f12(); if (r) return r;
  dirty(); r = f13(); if (r) return r;
  dirty(); r = f14(); if (r) return r;
  dirty(); r = f15(); if (r) return r;

  dirty(); r = f20(); if (r) return r;
  dirty(); r = f21(); if (r) return r;
  dirty(); r = f22(); if (r) return r;
  dirty(); r = f23(); if (r) return r;

  dirty(); r = f30(); if (r) return r;
  dirty(); r = f31(); if (r) return r;
  dirty(); r = f32(); if (r) return r;

  dirty(); r = f40(); if (r) return r;
  dirty(); r = f41(); if (r) return r;
  dirty(); r = f42(); if (r) return r;

  dirty(); r = f50(); if (r) return r;
  dirty(); r = f51(); if (r) return r;
  dirty(); r = f52(); if (r) return r;
  dirty(); r = f53(); if (r) return r;
  dirty(); r = f54(); if (r) return r;

  return 0;
}
