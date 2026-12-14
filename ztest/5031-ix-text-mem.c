// checks byte and word accesses through a pointer in assignments, add, sub and jumps

struct S {
  long l;
  short s;
  signed char sc;
  unsigned char uc;
  char c;
};

struct S g;
char buf[8];
int ibuf[4];
long lv;
int x;
int y;
int i1;
char gc;
int gi;

int main(void)
{
  struct S *p = &g;
  char *q = buf;
  int *r = ibuf;

  i1 = 3;
  gc = 55;
  gi = 1234;
  x = 100;

  p->l = 0x12003400L;
  lv = p->l;
  if (lv != 0x12003400L) return 1;
  p->l = 0x00AB00CDL;
  lv = p->l;
  if (lv != 0x00AB00CDL) return 2;

  q[i1] = gc;
  if (buf[3] != 55) return 20;
  q[i1] = gc + 1;
  if (buf[3] != 56) return 21;
  r[i1 - 2] = gi;
  if (ibuf[1] != 1234) return 22;
  r[i1 - 2] = gi + 1;
  if (ibuf[1] != 1235) return 23;

  p->sc = -5;
  p->uc = 200;
  p->s = 7;

  y = x + p->sc;
  if (y != 95) return 40;
  y = x + (int)p->uc * 2;
  if (y != 500) return 41;
  y = x + p->s * 2;
  if (y != 114) return 42;
  y = x - p->sc;
  if (y != 105) return 43;
  y = x - p->s * 2;
  if (y != 86) return 44;
  y = p->sc - x;
  if (y != -105) return 45;
  y = (x + gi) + p->sc;
  if (y != 1329) return 46;
  y = p->s * 2 + (x + gi);
  if (y != 1348) return 47;
  y = (int)p->uc * 2 + (x + gi);
  if (y != 1734) return 48;
  y = (x + gi) - p->sc;
  if (y != 1339) return 49;
  y = (x + gi) - p->s * 2;
  if (y != 1320) return 50;
  y = p->sc - (x + gi);
  if (y != -1339) return 51;

  p->l = -1;
  if (p->l < 0) y = 1; else y = 0;
  if (y != 1) return 60;
  p->l = 1;
  if (p->l >= 0) y = 1; else y = 0;
  if (y != 1) return 61;
  if (p->l < 0) y = 1; else y = 0;
  if (y != 0) return 62;
  if (x == 0 || p->l < 0) y = 1; else y = 0;
  if (y != 0) return 63;
  p->l = -1;
  if (x == 0 || p->l < 0) y = 1; else y = 0;
  if (y != 1) return 64;
  if (x != 0 && p->l >= 0) y = 1; else y = 0;
  if (y != 0) return 65;
  if (p->l < 0 || x == 0) y = 1; else y = 0;
  if (y != 1) return 66;
  p->l = 1;
  if (p->l < 0 || x == 0) y = 1; else y = 0;
  if (y != 0) return 67;
  if (p->l >= 0 || x == 0) y = 1; else y = 0;
  if (y != 1) return 68;

  p->c = 1;
  if (--p->c) return 80;
  p->c = 0;
  if (++p->c) y = 1; else y = 0;
  if (y != 1) return 81;
  p->c = 3;
  y = 0;
  while (--p->c) y++;
  if (y != 2) return 82;
  p->c = 0;
  if (x == 0 || ++p->c) y = 1; else y = 0;
  if (y != 1) return 83;
  p->c = 1;
  if (--p->c || x == 0) y = 1; else y = 0;
  if (y != 0) return 84;
  p->c = 0;
  if (++p->c || x == 0) y = 1; else y = 0;
  if (y != 1) return 85;
  return 0;
}
