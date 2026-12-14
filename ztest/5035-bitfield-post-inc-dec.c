// Check the old value, the new value and the adjacent fields.
struct S {
  unsigned u : 4;
  signed int s : 5;
  _Bool b : 1;
};

struct S a[2];
int i;
int r;

int main(void)
{
  int errors = 0;

  a[0].u = 15;
  a[0].s = 15;
  a[0].b = 1;

  i = 0;
  r = a[i++].u++;
  if (i != 1 || r != 15 || a[0].u != 0 || a[0].s != 15) {
    errors |= 1;
  }

  r = a[0].u--;
  if (r != 0 || a[0].u != 15 || a[0].s != 15) {
    errors |= 2;
  }

  r = a[0].s++;
  if (r != 15 || a[0].s != -16 || a[0].u != 15 || a[0].b != 1) {
    errors |= 4;
  }

  r = a[0].s--;
  if (r != -16 || a[0].s != 15 || a[0].u != 15 || a[0].b != 1) {
    errors |= 8;
  }

  r = a[0].b++;
  if (r != 1 || a[0].b != 1) {
    errors |= 16;
  }

  a[0].b = 0;
  r = a[0].b--;
  if (r != 0 || a[0].b != 1 || a[0].s != 15) {
    errors |= 32;
  }

  a[0].u++;
  if (a[0].u != 0 || a[0].s != 15) {
    errors |= 64;
  }

  return errors;
}
