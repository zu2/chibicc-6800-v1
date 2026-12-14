// Check the value of the postfix expression and the value stored in b.
_Bool b;
int r;

int main(void)
{
  int errors = 0;

  b = 1;
  r = b++;
  if (r != 1) {
    errors |= 1;
  }
  if (b != 1) {
    errors |= 2;
  }

  b = 0;
  r = b--;
  if (r != 0) {
    errors |= 4;
  }
  if (b != 1) {
    errors |= 8;
  }

  b = 0;
  r = b++;
  if (r != 0 || b != 1) {
    errors |= 16;
  }

  b = 1;
  r = b--;
  if (r != 1 || b != 0) {
    errors |= 32;
  }

  b = 0;
  b++;
  if (b != 1) {
    errors |= 64;
  }
  b--;
  if (b != 0) {
    errors |= 128;
  }

  return errors;
}
