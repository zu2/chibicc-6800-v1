// checks long x op= y with y not a constant
// x is a global, a local, a pointed long, and a struct member far from x

struct big { char pad[300]; long m; };

long g;
long *p;
long arr[1];
struct big b;
struct big *bp;

long ret(long x) { return x; }

int main(void)
{
  long x;
  long y;

  g = 0x00ffffffL;
  if ((g += ret(1)) != 0x01000000L) return 1;
  if ((g -= ret(1)) != 0x00ffffffL) return 2;
  g = 0x12345678L;
  if ((g &= ret(0x0f0f0f0fL)) != 0x02040608L) return 3;
  if ((g |= ret(0x10101010L)) != 0x12141618L) return 4;
  if ((g ^= ret(0xffffffffL)) != (long)0xedebe9e7L) return 5;
  g = 0;
  g -= ret(1);
  if (g != -1L) return 6;

  x = ret(0x7fffffffL);
  y = ret(1);
  if ((x += y) != (long)0x80000000L) return 10;
  if ((x -= y) != 0x7fffffffL) return 11;
  x &= ret(0x0000ffffL);
  if (x != 0x0000ffffL) return 12;
  x |= ret(0xffff0000L);
  if (x != -1L) return 13;
  x ^= ret(0x0000ffffL);
  if (x != (long)0xffff0000L) return 14;

  p = &arr[0];
  arr[0] = 0x0000ffffL;
  if ((*p += ret(1)) != 0x00010000L) return 20;
  if ((*p -= ret(0x00010001L)) != -1L) return 21;
  if ((*p &= ret(0x00ff00ffL)) != 0x00ff00ffL) return 22;
  if ((*p |= ret(0x01000100L)) != 0x01ff01ffL) return 23;
  if ((*p ^= ret(0x01ff01ffL)) != 0) return 24;

  bp = &b;
  b.m = 0xffffffffL;
  if ((bp->m += ret(1)) != 0) return 30;
  if ((bp->m -= ret(1)) != -1L) return 31;
  if ((bp->m &= ret(0x12345678L)) != 0x12345678L) return 32;
  if ((bp->m |= ret(0x01010101L)) != 0x13355779L) return 33;
  if ((bp->m ^= ret(0x13355779L)) != 0) return 34;
  if (b.m != 0) return 35;

  return 0;
}
