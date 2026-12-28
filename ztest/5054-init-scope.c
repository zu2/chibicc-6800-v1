enum { N = 1 };

int main(void)
{
  int a[] = {N, sizeof(enum { N = 2 })};
  return a[0] != 1;
}
