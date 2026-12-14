// Check the result and the stored value of prefix ++ and --.
_Bool b;
float f;
struct S {
  unsigned u : 4;
  signed int s : 5;
  _Bool b : 1;
} a[2];
int rows[3][3];

int check(int n)
{
  int (*p)[n] = rows;
  int (*q)[n] = ++p;
  if (q != rows + 1 || p != q) {
    return 1;
  }
  q = --p;
  if (q != rows || p != q) {
    return 2;
  }
  return 0;
}

int main(void)
{
  b = 1;
  int r = ++b;
  if (r != 1 || b != 1) {
    return 3;
  }
  r = --b;
  if (r != 0 || b != 0) {
    return 4;
  }
  r = --b;
  if (r != 1 || b != 1) {
    return 5;
  }

  f = 1.5f;
  float x = ++f;
  if (x != 2.5f || f != x) {
    return 6;
  }
  x = --f;
  if (x != 1.5f || f != x) {
    return 7;
  }

  a[0].u = 15;
  a[0].s = -2;
  int i = 0;
  r = ++a[i++].u;
  if (i != 1 || r != 0 || a[0].u != 0 || a[0].s != -2) {
    return 8;
  }
  r = --a[0].s;
  if (r != -3 || a[0].s != -3 || a[0].u != 0) {
    return 9;
  }
  r = --a[0].b;
  if (r != 1 || a[0].b != 1 || a[0].s != -3) {
    return 10;
  }
  return check(3);
}
