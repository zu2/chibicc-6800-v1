long wide = (long)(char *)-1;
unsigned long uwide = (unsigned long)(char *)0x12345678L;
int same = (char *)-1 == (char *)0xffff;
_Bool nonzero = (char *)0x10000L;
int cond = (char *)0x10000L ? 1 : 0;

struct S {
  char tag;
  char buf[2];
} s;

char *buf = s.buf;
char (*array)[2] = &s.buf;

// 16-bit address + member offset
long member = (long)((struct S *)0xffff)->buf;
long address = (long)&((struct S *)0xffff)->buf;

char *p;

int main(void)
{
  if (wide != 65535L) return 1;
  if (uwide != 0x5678UL) return 2;
  if (!same) return 3;
  if (nonzero) return 4;
  if (cond) return 5;

  if ((char *)-1 != (char *)0xffff) return 6;
  if (!((char *)-2 < (char *)0xffff)) return 7;
  if (!((char *)-1 <= (char *)0xffff)) return 8;
  if ((char *)-1 > (char *)0xffff) return 9;
  if (!((char *)0xffff >= (char *)-1)) return 10;

  if (buf != s.buf) return 11;
  if (array != &s.buf) return 12;
  if (member != 0) return 13;
  if (address != 0) return 14;

  p = (char *)0xffff;
  if (p > (char *)-1) return 15;
  if (!(p <= (char *)-1)) return 16;
  if (p <= (char *)0xfffe) return 17;
  if (!(p > (char *)0xfffe)) return 18;
  p = (char *)0xfffe;
  if (p > (char *)0xfffe) return 19;
  if (!(p <= (char *)0xfffe)) return 20;
  return 0;
}
