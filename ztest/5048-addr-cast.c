int array[8];
int *ptr = &array[3];
unsigned addr = (unsigned)array;
unsigned before = (unsigned)(array + 3);
unsigned after = (unsigned)array + 3;
unsigned char low = (unsigned char)(char *)0x1234;
unsigned long wide = (unsigned long)(char *)0x1234;

int main(void)
{
  if (addr != (unsigned)array) return 1;
  if (before != addr + 6) return 2;
  if (after != addr + 3) return 3;
  if (ptr != array + 3) return 4;
  if (low != 0x34) return 5;
  if (wide != 0x1234UL) return 6;
  if ((unsigned char)ptr != (before & 255)) return 7;
  if ((unsigned long)ptr != before) return 8;
  return 0;
}

#if 0
// chibicc-6800 supports only 16-bit relocations in static initializers.
// Each declaration below must fail, even with a 16-bit destination.
unsigned char byte = (unsigned)array;
unsigned long value = (unsigned)array;
unsigned char lo = (unsigned char)array;
unsigned char hi = (unsigned)array >> 8;
unsigned long base = (unsigned long)array;
unsigned narrow = (unsigned char)array + 1;
unsigned cond = 1 ? (unsigned char)array : 0;
int *badptr = (int *)(unsigned char)array;
unsigned back = (unsigned)(unsigned long)array;
#endif
