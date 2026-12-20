#include <stdarg.h>

int check(int expected, ...)
{
  va_list ap;
  va_start(ap, expected);
  int value = va_arg(ap, int);
  int tail = va_arg(ap, int);
  va_end(ap);
  return value != expected || tail != 0x3456;
}

int check_mixed(int first, unsigned char tag, int last, ...)
{
  va_list ap;
  va_start(ap, last);
  int count = va_arg(ap, int);
  int delta = va_arg(ap, int);
  int flag = va_arg(ap, int);
  long tail = va_arg(ap, long);
  va_end(ap);
  return first != 1 || tag != 0xab || last != 0x1234 ||
         count != 255 || delta != -128 || flag != 1 || tail != 0x12345678L;
}

int (*fp)(int, ...) = check;
int (*mixed)(int, unsigned char, int, ...) = check_mixed;
unsigned char count;
signed char delta;
_Bool flag;

int main(void)
{
  count = 255;
  delta = -128;
  flag = 1;
  if (check(255, count, 0x3456)) return 1;
  if (fp(255, count, 0x3456)) return 2;
  if (fp(-128, delta, 0x3456)) return 3;
  if (fp(1, flag, 0x3456)) return 4;
  if (fp(0, (_Bool)0, 0x3456)) return 5;
  if (mixed(1, 0xab, 0x1234, count, delta, flag, 0x12345678L)) return 6;
  return 0;
}
