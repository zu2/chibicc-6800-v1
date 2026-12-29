static int check(const unsigned char *p, int n, int value,
                 int off1, int val1, int off2, int val2)
{
  for (int i = 0; i < n; i++) {
    int expected = i == off1 ? val1 : i == off2 ? val2 : value;
    if (p[i] != expected) return 0;
  }
  return 1;
}

static int direct(void)
{
  unsigned char a[] = {0, 1, 2, 3, 0, 1, 2, 3};
  int b[4] = {1, 1, 1, 1};
  for (int i = 0; i < 8; i++) {
    if (a[i] != (i & 3)) return 0;
  }
  for (int i = 0; i < 4; i++) {
    if (b[i] != 1) return 0;
  }
  return 1;
}

static int sparse(void)
{
  unsigned char guard1[8] = "guard";
  unsigned char a[500] = {[0] = 3, [255] = 9};
  unsigned char guard2[8] = "guard";
  return guard1[4] == 'd' && guard2[4] == 'd'
      && check(a, sizeof(a), 0, 0, 3, 255, 9);
}

static int fill(void)
{
  unsigned char a[511] = {[0 ... 510] = 0xff};
  unsigned char b[513] = {[0 ... 512] = 0x81, [3] = 2};
  return check(a, sizeof(a), 0xff, -1, 0, -1, 0)
      && check(b, sizeof(b), 0x81, 3, 2, -1, 0);
}

static int pair(const unsigned char *p, int n)
{
  return n == 7 && p[0] == 1 && p[1] == 2 && p[2] == 3 && p[3] == 1;
}

static int compound(void)
{
  return pair((unsigned char[]){1, 2, 3, 1}, 7);
}

int main(void)
{
  if (!direct()) return 1;
  if (!sparse()) return 2;
  if (!fill()) return 3;
  if (!compound()) return 4;
  return 0;
}
