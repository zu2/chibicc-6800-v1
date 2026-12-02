// checks writing and reading through a pointer that is itself read from memory
// for example *pa[i] = c, pa[i][k] = c, *sa[i].p = c, **pp = c and **ppa[i]

char ca[4];
int  ia[4];
char *pa[3];
int  *ipa[3];
struct S { char *p; int *q; } sa[2];
char **pp;
char **ppa[2];
int i;
char c;
int n;

int main(void)
{
  pa[0] = &ca[0]; pa[1] = &ca[1]; pa[2] = &ca[2];
  ipa[0] = &ia[0]; ipa[1] = &ia[1]; ipa[2] = &ia[2];
  sa[0].p = &ca[3]; sa[0].q = &ia[3];
  sa[1].p = &ca[0]; sa[1].q = &ia[0];
  pp = &pa[2];

  i = 1; c = 7; n = 0x1234;
  *pa[i] = c;
  if (ca[1] != 7) return 1;
  pa[i][2] = c + 1;
  if (ca[3] != 8) return 2;
  *ipa[i] = n;
  if (ia[1] != 0x1234) return 3;
  ipa[i][1] = -n;
  if (ia[2] != -0x1234) return 4;
  i = 0;
  *sa[i].p = 9;
  if (ca[3] != 9) return 5;
  *sa[i].q = 300;
  if (ia[3] != 300) return 6;
  i = 1;
  sa[i].p[1] = 10;
  if (ca[1] != 10) return 7;
  **pp = 11;
  if (ca[2] != 11) return 8;
  if (**pp + *pa[0] != 11 + ca[0]) return 9;

  ppa[0] = &pa[0]; ppa[1] = &pa[1];
  i = 1;
  if (**ppa[i] != 10) return 10;
  if (ppa[i][1][1] != 9) return 11;
  **ppa[i] = 12;
  if (ca[1] != 12) return 12;

  return 0;
}
