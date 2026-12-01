// checks *p++ = x and *p-- = x through a global pointer
// the pointer must move after the store, and the value must stay

char buf[4];
int ibuf[4];
char *p;
int *ip;
int **pp;
int *parr[3];
_Bool bbuf[2];
_Bool *bp;
char c;
int n;

int main(void)
{
  char r;

  p = buf;
  c = 5;
  *p++ = c;
  *p++ = 6;
  *p++ = 0;
  if (buf[0] != 5 || buf[1] != 6 || buf[2] != 0) return 1;
  if (p != buf + 3) return 2;

  buf[2] = 9;
  p = buf + 2;
  c = 7;
  *p-- = c;
  if (buf[2] != 7 || p != buf + 1) return 3;
  *p-- = 0;
  if (buf[1] != 0 || p != buf) return 4;

  p = buf;
  c = -3;
  r = (*p++ = c);
  if (r != -3 || buf[0] != -3 || p != buf + 1) return 5;

  ip = ibuf;
  n = 0x1234;
  *ip++ = n;
  *ip++ = -2;
  *ip++ = 0;
  if (ibuf[0] != 0x1234 || ibuf[1] != -2 || ibuf[2] != 0) return 10;
  if (ip != ibuf + 3) return 11;
  ibuf[2] = 1;
  ip = ibuf + 2;
  *ip-- = 0;
  if (ibuf[2] != 0 || ip != ibuf + 1) return 12;
  *ip-- = n;
  if (ibuf[1] != 0x1234 || ip != ibuf) return 13;

  pp = parr;
  *pp++ = ip;
  *pp++ = 0;
  if (parr[0] != ibuf || parr[1] != 0 || pp != parr + 2) return 20;

  bp = bbuf;
  n = 0x100;
  *bp++ = n;
  if (bbuf[0] != 1 || bp != bbuf + 1) return 30;

  return 0;
}
