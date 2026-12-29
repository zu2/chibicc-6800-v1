struct S {
  int x, y;
};

static int n;

static int f(void)
{
  return ++n;
}

static struct S g(void)
{
  struct S s = {f(), 7};
  return s;
}

int main(void)
{
  int a[4] = {[0 ... 3] = f(), [1] = 9};
  if (n != 1 || a[0] != 1 || a[1] != 9 || a[2] != 1 || a[3] != 1) return 1;

  struct S b[3] = {[0 ... 2] = {f(), f()}, [1].x = 9};
  if (n != 3 || b[1].x != 9 || b[2].x != b[0].x) return 2;
  if (b[0].y != b[1].y || b[0].y != b[2].y || b[0].x + b[0].y != 5) return 3;

  struct S c[2] = {[0 ... 1] = g(), [0].y = 8};
  if (n != 4 || c[0].x != 4 || c[0].y != 8 || c[1].x != 4 || c[1].y != 7) return 4;

  struct S d[2] = {[0 ... 1] = (struct S){f(), 11}, [0].y = 12};
  if (n != 5 || d[0].x != 5 || d[0].y != 12 || d[1].x != 5 || d[1].y != 11) return 5;
  return 0;
}
