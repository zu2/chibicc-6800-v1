// checks reading through a pointer that is itself read from memory
// for example *pa[i], pa[i][k], *sa[i].p and elements of a VLA

char ca[4] = { 1, 2, 3, 4 };
int  ia[4] = { 0x1234, -2, 300, 7 };
char *pa[3];
int  *ipa[3];
struct S { char *p; int *q; } sa[2];
int i;
int gn = 4;

int f4(int a, int b, int c, int d) { return a + b + c + d; }

int vla(void)
{
  char a[gn];
  int  b[gn];

  a[0] = 5;
  a[3] = 6;
  b[1] = 0x1111;
  b[2] = -3;
  f4(1, 2, 3, 4);
  return a[0] + a[3] + b[1] + b[2];
}

int main(void)
{
  pa[0] = &ca[0]; pa[1] = &ca[1]; pa[2] = &ca[2];
  ipa[0] = &ia[0]; ipa[1] = &ia[1]; ipa[2] = &ia[2];
  sa[0].p = &ca[3]; sa[0].q = &ia[3];
  sa[1].p = &ca[0]; sa[1].q = &ia[0];

  i = 1;
  if (*pa[i] != 2) return 1;
  if (pa[i][2] != 4) return 2;
  if (*ipa[i] != -2) return 3;
  if (ipa[i][1] != 300) return 4;
  if (ipa[0][0] != 0x1234) return 5;
  i = 0;
  if (*sa[i].p != 4) return 6;
  if (*sa[i].q != 7) return 7;
  i = 1;
  if (sa[i].p[1] != 2) return 8;
  if (sa[i].q[1] != -2) return 9;

  if (vla() != 5 + 6 + 0x1111 - 3) return 10;

  return 0;
}
