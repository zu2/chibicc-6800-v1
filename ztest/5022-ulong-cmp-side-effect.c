// checks that an unsigned long compared with 0 still runs the side effect of its operand
unsigned long **gpp;
unsigned long *gtab[4];
unsigned long gv[4];
unsigned long gl;
int gn;

int f1(void) { if (**gpp++ < 0) return 1; return 0; }
int f2(void) { if (**gpp++ >= 0) return 1; return 0; }
int f3(void) { if (0 > **gpp++) return 1; return 0; }
int f4(void) { if (0 <= **gpp++) return 1; return 0; }

int t1(void) { if (!(**gpp++ >= 0)) return 1; return 0; }
int t2(void) { if (!(**gpp++ < 0)) return 1; return 0; }

int o1(void) { if (**gpp++ < 0 || gn) return 1; return 0; }
int o2(void) { if (**gpp++ >= 0 || gn) return 1; return 0; }
int d1(void) { int k = 0; do { k++; } while (**gpp++ < 0); return k; }
int d2(void) { int k = 0; do { k++; } while (k < 3 && **gpp++ >= 0); return k; }

int p1(void) { if (gl < 0) return 1; return 0; }
int p2(void) { if (gl >= 0) return 1; return 0; }

int main(void)
{
  gv[0] = 5;
  gtab[0] = gv;
  gtab[1] = gv;
  gtab[2] = gv;
  gtab[3] = gv;
  gl = 7;
  gn = 0;

  gpp = gtab;
  if (f1() != 0) return 1;
  if (gpp != gtab + 1) return 2;
  gpp = gtab;
  if (f2() != 1) return 3;
  if (gpp != gtab + 1) return 4;
  gpp = gtab;
  if (f3() != 0) return 5;
  if (gpp != gtab + 1) return 6;
  gpp = gtab;
  if (f4() != 1) return 7;
  if (gpp != gtab + 1) return 8;

  gpp = gtab;
  if (t1() != 0) return 20;
  if (gpp != gtab + 1) return 21;
  gpp = gtab;
  if (t2() != 1) return 22;
  if (gpp != gtab + 1) return 23;

  gpp = gtab;
  if (o1() != 0) return 40;
  if (gpp != gtab + 1) return 41;
  gpp = gtab;
  if (o2() != 1) return 42;
  if (gpp != gtab + 1) return 43;
  gpp = gtab;
  if (d1() != 1) return 44;
  if (gpp != gtab + 1) return 45;
  gpp = gtab;
  if (d2() != 3) return 46;
  if (gpp != gtab + 2) return 47;

  if (p1() != 0) return 60;
  if (p2() != 1) return 61;

  return 0;
}
