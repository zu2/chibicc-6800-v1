// checks that chibicc keeps the explicit 0 store after an initializer expression writes the same element
// (gcc returns 7 for a[1] here and clang returns 0, so only chibicc is checked)

int set_second(int *p)
{
  p[1] = 7;
  return 1;
}

int main(void)
{
  int a[3] = {set_second(a), 0};
  if (a[1] != 0) return 1;
  return 0;
}
