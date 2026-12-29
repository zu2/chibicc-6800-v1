struct S {
  int x;
  int a[3];
  char s[4];
  unsigned int b:3;
  unsigned int c:5;
};

struct T {
  struct S s;
};

static struct T g = {
  .s = {1, {2, 3, 4}, "abc", 5, 17},
  .s.a = {9},
  .s.s[1] = 'X',
  .s.b = 0,
};

struct A {
  int x;
};

struct B {
  struct A a;
  int y;
};

static int partial(void)
{
  struct P {
    char pad[252];
    char a[6], b[6], c[8];
  };
  struct Q {
    struct P p;
  };
  struct P src = {.pad[251] = 9, .a = "aaaaa", .b = "bbbbb", .c = "ccccccc"};
  struct Q t = {.p = src, .p.a = "12345", .p.b = {}, .p.c = "xyz"};
  if (t.p.pad[251] != 9 || t.p.a[0] != '1' || t.p.a[4] != '5' || t.p.a[5]) return 1;
  if (t.p.b[0] || t.p.b[5] || t.p.c[0] != 'x' || t.p.c[2] != 'z' || t.p.c[7]) return 2;
  return 0;
}

int main(void)
{
  struct S src = {1, {2, 3, 4}, "abc", 5, 17};
  struct T t = {
    .s = src,
    .s.x = 8,
    .s.a = {9},
    .s.s[1] = 'X',
    .s.b = 0,
  };
  struct T u = {.s = src, .s.a = {}, .s.s = "z"};

  if (g.s.a[0] != 9 || g.s.a[1] || g.s.a[2]) return 1;
  if (g.s.s[0] != 'a' || g.s.s[1] != 'X' || g.s.s[2] != 'c') return 2;
  if (g.s.b || g.s.c != 17) return 3;
  if (t.s.x != 8 || t.s.a[0] != 9 || t.s.a[1] || t.s.a[2]) return 4;
  if (t.s.s[0] != 'a' || t.s.s[1] != 'X' || t.s.s[2] != 'c') return 5;
  if (t.s.b || t.s.c != 17) return 6;
  if (u.s.x != 1 || u.s.a[0] || u.s.a[1] || u.s.a[2]) return 7;
  struct A a = {12};
  struct B b[1] = {a, 13};
  if (b[0].a.x != 12 || b[0].y != 13) return 9;
  if (partial()) return 10;
  if (u.s.s[0] != 'z' || u.s.s[1] || u.s.s[2] || u.s.s[3]) return 8;
  return 0;
}
