// checks *p++, *p--, *++p, *--p, also when D holds a value while the pointer goes into X

char cbuf[300];
int ibuf[6] = { 0x1234, 0x5678, 0x9abc, 0x0def, 0x1111, 0x2222 };
char *gcp;
int *gip;
char *cend;
int *iend;

struct holder {
  int pad;
  char *cp;
  int *ip;
  int n;
};

char lc_pre_inc(char *p)  { char v = *++p; cend = p; return v; }
char lc_pre_dec(char *p)  { char v = *--p; cend = p; return v; }
char lc_post_inc(char *p) { char v = *p++; cend = p; return v; }
char lc_post_dec(char *p) { char v = *p--; cend = p; return v; }
int li_pre_inc(int *p)    { int v = *++p; iend = p; return v; }
int li_pre_dec(int *p)    { int v = *--p; iend = p; return v; }
int li_post_inc(int *p)   { int v = *p++; iend = p; return v; }
int li_post_dec(int *p)   { int v = *p--; iend = p; return v; }

char mc_pre_inc(struct holder *h)  { return *++h->cp; }
char mc_pre_dec(struct holder *h)  { return *--h->cp; }
char mc_post_inc(struct holder *h) { return *h->cp++; }
char mc_post_dec(struct holder *h) { return *h->cp--; }
int mi_pre_inc(struct holder *h)   { return *++h->ip; }
int mi_pre_dec(struct holder *h)   { return *--h->ip; }
int mi_post_inc(struct holder *h)  { return *h->ip++; }
int mi_post_dec(struct holder *h)  { return *h->ip--; }

char gc_pre_inc(void)  { return *++gcp; }
char gc_post_dec(void) { return *gcp--; }
int gi_pre_dec(void)   { return *--gip; }
int gi_post_inc(void)  { return *gip++; }

// D holds a when the pointer goes into X
int da_li_pre_inc(int a, int *p)   { return a + *++p; }
int da_li_post_dec(int a, int *p)  { return a + *p--; }
int da_lc_pre_inc(int a, char *p)  { return a + *++p; }
int da_lc_post_dec(int a, char *p) { return a + *p--; }
int da_mi_pre_inc(int a, struct holder *h)  { return a + *++h->ip; }
int da_mi_post_dec(int a, struct holder *h) { return a + *h->ip--; }
int da_mc_post_inc(int a, struct holder *h) { return a + *h->cp++; }

void st_li_pre_inc(int *p, int v)   { *++p = v; iend = p; }
void st_li_post_dec(int *p, int v)  { *p-- = v; iend = p; }
void st_lc_pre_dec(char *p, char v) { *--p = v; cend = p; }
void st_lc_post_inc(char *p, char v) { *p++ = v; cend = p; }
void st_mi_post_inc(struct holder *h, int v) { *h->ip++ = v; }
void st_mc_pre_inc(struct holder *h, char v) { *++h->cp = v; }

void un_post(struct holder *h) { h->n++; h->n--; h->n++; h->n++; }
void un_pre(struct holder *h)  { ++h->n; --h->n; --h->n; }

int main(void)
{
  int i;
  char *lo_ff;
  struct holder h;

  for (i = 0; i < 300; i++) {
    cbuf[i] = i;
  }
  // lo_ff has 0xff in its low byte, so lo_ff + 1 carries into the high byte.
  lo_ff = cbuf + ((0xff - (unsigned)cbuf) & 0xff);

  if (lc_pre_inc(cbuf + 5) != 6 || cend != cbuf + 6) return 1;
  if (lc_pre_dec(cbuf + 5) != 4 || cend != cbuf + 4) return 2;
  if (lc_post_inc(cbuf + 5) != 5 || cend != cbuf + 6) return 3;
  if (lc_post_dec(cbuf + 5) != 5 || cend != cbuf + 4) return 4;
  if (lc_pre_inc(lo_ff) != lo_ff[1] || cend != lo_ff + 1) return 5;
  if (lc_pre_dec(lo_ff + 1) != lo_ff[0] || cend != lo_ff) return 6;
  if (li_pre_inc(ibuf + 1) != (int)0x9abc || iend != ibuf + 2) return 7;
  if (li_pre_dec(ibuf + 1) != 0x1234 || iend != ibuf) return 8;
  if (li_post_inc(ibuf + 1) != 0x5678 || iend != ibuf + 2) return 9;
  if (li_post_dec(ibuf + 1) != 0x5678 || iend != ibuf) return 10;

  h.cp = cbuf + 20;
  if (mc_pre_inc(&h) != 21 || h.cp != cbuf + 21) return 20;
  if (mc_pre_dec(&h) != 20 || h.cp != cbuf + 20) return 21;
  if (mc_post_inc(&h) != 20 || h.cp != cbuf + 21) return 22;
  if (mc_post_dec(&h) != 21 || h.cp != cbuf + 20) return 23;
  h.cp = lo_ff;
  if (mc_pre_inc(&h) != lo_ff[1] || h.cp != lo_ff + 1) return 24;
  if (mc_pre_dec(&h) != lo_ff[0] || h.cp != lo_ff) return 25;
  h.ip = ibuf + 2;
  if (mi_pre_inc(&h) != 0x0def || h.ip != ibuf + 3) return 26;
  if (mi_pre_dec(&h) != (int)0x9abc || h.ip != ibuf + 2) return 27;
  if (mi_post_inc(&h) != (int)0x9abc || h.ip != ibuf + 3) return 28;
  if (mi_post_dec(&h) != 0x0def || h.ip != ibuf + 2) return 29;

  gcp = cbuf + 40;
  if (gc_pre_inc() != 41 || gcp != cbuf + 41) return 30;
  if (gc_post_dec() != 41 || gcp != cbuf + 40) return 31;
  gip = ibuf + 3;
  if (gi_pre_dec() != (int)0x9abc || gip != ibuf + 2) return 32;
  if (gi_post_inc() != (int)0x9abc || gip != ibuf + 3) return 33;

  if (da_li_pre_inc(1, ibuf + 3) != 0x1112) return 40;
  if (da_li_post_dec(1, ibuf + 3) != 0x0df0) return 41;
  if (da_lc_pre_inc(1000, cbuf + 50) != 1051) return 42;
  if (da_lc_post_dec(1000, cbuf + 50) != 1050) return 43;
  h.ip = ibuf + 3;
  if (da_mi_pre_inc(1, &h) != 0x1112 || h.ip != ibuf + 4) return 44;
  if (da_mi_post_dec(1, &h) != 0x1112 || h.ip != ibuf + 3) return 45;
  h.cp = cbuf + 60;
  if (da_mc_post_inc(1000, &h) != 1060 || h.cp != cbuf + 61) return 46;

  st_li_pre_inc(ibuf + 4, 0x4444);
  if (ibuf[5] != 0x4444 || iend != ibuf + 5) return 50;
  st_li_post_dec(ibuf + 4, 0x5555);
  if (ibuf[4] != 0x5555 || iend != ibuf + 3) return 51;
  st_lc_pre_dec(cbuf + 70, 101);
  if (cbuf[69] != 101 || cend != cbuf + 69) return 52;
  st_lc_post_inc(cbuf + 80, 102);
  if (cbuf[80] != 102 || cend != cbuf + 81) return 53;
  h.ip = ibuf + 4;
  st_mi_post_inc(&h, 0x6666);
  if (ibuf[4] != 0x6666 || h.ip != ibuf + 5) return 54;
  h.cp = cbuf + 90;
  st_mc_pre_inc(&h, 103);
  if (cbuf[91] != 103 || h.cp != cbuf + 91) return 55;

  h.n = 0x00ff;
  un_post(&h);
  if (h.n != 0x0101) return 60;
  un_pre(&h);
  if (h.n != 0x0100) return 61;
  h.n = 0;
  un_pre(&h);
  if (h.n != -1) return 62;

  return 0;
}
