struct S {
  int n;
  int a[];
};

static struct S g = {.n = 3, .a = {[4] = 7}, .a = {1}};
static int a[] = {[5] = 7, [1] = 3, 4};
static struct S h = {.n = 2, .a = {[3] = 8}, .a[1] = 5};

int main(void)
{
  struct S s = {.n = 3, .a = {[4] = 7}, .a = {1}};
  int b[] = {[5] = 7, [1] = 3, 4};
  if (sizeof(g) != 4 || g.n != 3 || g.a[0] != 1) return 1;
  if (sizeof(s) != 4 || s.n != 3 || s.a[0] != 1) return 2;
  if (sizeof(a) != 12 || a[1] != 3 || a[2] != 4 || a[5] != 7) return 3;
  if (sizeof(b) != 12 || b[1] != 3 || b[2] != 4 || b[5] != 7) return 4;
  if (sizeof(h) != 10 || h.a[1] != 5 || h.a[3] != 8) return 5;
  return 0;
}
