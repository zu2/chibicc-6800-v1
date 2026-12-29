// Initializer side effects need not follow initializer-list order.

int set_second(int *p)
{
  p[1] = 7;
  return 1;
}

int main(void)
{
  int a[3] = {set_second(a), 0};
  if (a[0] != 1 || a[2] != 0) return 1;
  if (a[1] != 0 && a[1] != 7) return 2;
  return 0;
}
