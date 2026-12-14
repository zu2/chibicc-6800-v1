// Rounding can make (f + 1) - 1 differ from f.
float f;
float r;
float a[2];
int i;

int main(void)
{
  int errors = 0;

  f = 1e-10f;
  r = f++;
  if (r != 1e-10f || f != 1.0f) {
    errors |= 1;
  }

  f = 1e-10f;
  r = f--;
  if (r != 1e-10f || f != -1.0f) {
    errors |= 2;
  }

  i = 0;
  a[0] = 1.5f;
  r = a[i++]++;
  if (i != 1 || r != 1.5f || a[0] != 2.5f) {
    errors |= 4;
  }

  f = 1.5f;
  f++;
  if (f != 2.5f) {
    errors |= 8;
  }
  f--;
  if (f != 1.5f) {
    errors |= 16;
  }
  return errors;
}
