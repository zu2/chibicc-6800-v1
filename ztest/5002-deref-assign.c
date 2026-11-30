// checks *(p = q), also when D holds a value while the pointer goes into X

char cbuf[100];
int ibuf[4] = { 0x1234, 0x5678, 0x9abc, 0x0def };
char *gp;
int *gip;
char *cend;

struct holder {
  int pad;
  char *cp;
  int *ip;
};

char lc(char *p, char *q) { char v = *(p = q); cend = p; return v; }
int li(int *p, int *q)    { return *(p = q); }
char mc(struct holder *h, char *q) { return *(h->cp = q); }
int mi(struct holder *h, int *q)   { return *(h->ip = q); }
char gc(char *q) { return *(gp = q); }
int gi(int *q)   { return *(gip = q); }
int da_li(int a, int *p, int *q)  { return a + *(p = q); }
int da_gi(int a, int *q)          { return a + *(gip = q); }
void st_lc(char *p, char *q, char v) { *(p = q) = v; cend = p; }
void st_gi(int *q, int v)            { *(gip = q) = v; }

int main(void)
{
  int i;
  struct holder h;

  for (i = 0; i < 100; i++) {
    cbuf[i] = i;
  }

  if (lc(cbuf, cbuf + 5) != 5 || cend != cbuf + 5) return 1;
  if (li(ibuf, ibuf + 2) != (int)0x9abc) return 2;
  if (mc(&h, cbuf + 7) != 7 || h.cp != cbuf + 7) return 3;
  if (mi(&h, ibuf + 1) != 0x5678 || h.ip != ibuf + 1) return 4;
  if (gc(cbuf + 9) != 9 || gp != cbuf + 9) return 5;
  if (gi(ibuf + 3) != 0x0def || gip != ibuf + 3) return 6;

  if (da_li(1, ibuf, ibuf + 3) != 0x0df0) return 10;
  if (da_gi(1, ibuf + 1) != 0x5679 || gip != ibuf + 1) return 11;

  st_lc(cbuf, cbuf + 20, 101);
  if (cbuf[20] != 101 || cend != cbuf + 20) return 20;
  st_gi(ibuf + 2, 0x4321);
  if (ibuf[2] != 0x4321 || gip != ibuf + 2) return 21;

  return 0;
}
