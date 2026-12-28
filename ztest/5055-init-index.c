enum { N = 1 };

int main(void)
{
  int a[] = {[N] = 7, sizeof(enum { N = 2 })};
  return sizeof(a) / sizeof(a[0]) != 3 || a[1] != 7;
}
