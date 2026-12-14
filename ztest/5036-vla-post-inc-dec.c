// Check postfix ++ and -- on a pointer to a variable-length array.
int a[3][3];

int check(int n)
{
  int (*p)[n] = a;
  int (*q)[n];

  q = p++;
  if (q != &a[0] || p != &a[1]) {
    return 1;
  }

  q = p--;
  if (q != &a[1] || p != &a[0]) {
    return 2;
  }

  p++;
  if (p != &a[1]) {
    return 3;
  }
  p--;
  if (p != &a[0]) {
    return 4;
  }
  return 0;
}

int main(void)
{
  return check(3);
}
