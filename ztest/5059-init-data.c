static int string_init(void)
{
  char str[8] = "abc";
  return str[0] == 'a' && str[2] == 'c' && str[7] == 0;
}

static int f(int n)
{
  return n + 1;
}

struct S {
  int a[3];
  unsigned int b:3;
  unsigned int c:5;
  char str[5];
};

static struct S g = {{1, 2, 3}, 5, 17, "abc"};

int main(void)
{
  if (!string_init()) return 1;

  int a[5] = {0, 0, f(2), 0, 0};
  int b[5] = {1, 1, f(3), 1, 1};
  int c[4] = {0, 0, 0, 0};
  struct S s = {{1, f(1), 3}, 5, f(16), "abc"};
  struct S t = s;

  if (a[0] || a[1] || a[2] != 3 || a[3] || a[4]) return 2;
  if (b[0] != 1 || b[1] != 1 || b[2] != 4 || b[3] != 1 || b[4] != 1) return 3;
  if (c[0] || c[1] || c[2] || c[3]) return 4;
  if (t.a[0] != g.a[0] || t.a[1] != g.a[1] || t.a[2] != g.a[2]) return 5;
  if (t.b != g.b || t.c != g.c) return 6;
  if (t.str[0] != 'a' || t.str[2] != 'c' || t.str[4] != 0) return 7;
  return 0;
}
