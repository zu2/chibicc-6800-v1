// Check += and -= on a pointer to a variable-length array.
int a[3][3];

int check(int n)
{
  int (*p)[n] = a;
  int (**q)[n] = &p;
  int err = 0;

  *q += 1;
  if (p != &a[1]) {
    err |= 1;
  }

  p = &a[2];
  *q -= 1;
  if (p != &a[1]) {
    err |= 2;
  }

  return err;
}

int main(void)
{
  return check(3);
}
