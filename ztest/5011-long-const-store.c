// checks storing a long constant whose value is not used
// the target is a global, a pointed long, a member, and a local

struct s { int a; long m; };

long g;
long *p;
long arr[1];
struct s st;
struct s *sp;

long ret(long x) { return x; }

int main(void)
{
  long x;

  g = 0;
  if (g != 0) return 1;
  g = 0x00010001L;
  if (g != 0x00010001L) return 2;
  g = 0x00010000L;
  if (g != 0x00010000L) return 3;
  g = 0x00000001L;
  if (g != 0x00000001L) return 4;
  g = 0xffff0000L;
  if (g != (long)0xffff0000L) return 5;
  g = 0x0000ffffL;
  if (g != 0x0000ffffL) return 6;
  g = 0x12345678L;
  if (g != 0x12345678L) return 7;

  p = &arr[0];
  *p = 0x12345678L;
  if (arr[0] != 0x12345678L) return 10;
  *p = 0;
  if (arr[0] != 0) return 11;
  *p = 0xffffffffL;
  if (arr[0] != -1L) return 12;
  *p = 0x00ff0000L;
  if (arr[0] != 0x00ff0000L) return 13;
  *p = 0x01010101L;
  if (arr[0] != 0x01010101L) return 14;

  sp = &st;
  st.a = 0x1234;
  sp->m = 0x87654321L;
  if (st.m != (long)0x87654321L) return 20;
  if (st.a != 0x1234) return 21;

  x = ret(-1);
  x = 0x00000100L;
  if (x != 0x00000100L) return 30;
  x = 0;
  if (x != 0) return 31;

  return 0;
}
