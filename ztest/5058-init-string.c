char a[] = {"abc",};
char b[3] = {"abc"};
unsigned char c[] = {"def"};
signed char d[5] = {"ghi"};
char e[2][4] = {"abc", {"def"}};
char *f[] = {"abc"};
char *g[1][2] = {"abc", "def"};

int main(void)
{
  if (sizeof(a) != 4 || a[3] != 0 || b[2] != 'c') return 1;
  if (sizeof(c) != 4 || c[2] != 'f' || d[0] != 'g' || d[4] != 0) return 2;
  if (e[0][2] != 'c' || e[1][2] != 'f') return 3;
  if (f[0][1] != 'b' || g[0][1][1] != 'e') return 4;
  return 0;
}
