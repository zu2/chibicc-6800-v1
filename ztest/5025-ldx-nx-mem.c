// checks code that loads IX from a pointer stored in memory (struct member or local variable)

struct S { int x, y; };
struct T { struct S *s; unsigned short n; short m; int *p; char *c; struct T *next; };

struct S sv[4] = {{1, 2}, {3, 4}, {5, 6}, {7, 8}};
int iv[6] = {10, 11, 12, 13, 14, 15};
char cv[6] = {20, 21, 22, 23, 24, 25};
struct T tv;
struct T tw;

void setup(void)
{
  tv.s = &sv[1];
  tv.n = 3;
  tv.m = -8;
  tv.p = &iv[1];
  tv.c = &cv[1];
  tv.next = &tw;
  tw.s = &sv[2];
  tw.n = 4;
  tw.m = 8;
  tw.p = &iv[3];
  tw.c = &cv[3];
  tw.next = 0;
  sv[1].y = 4;
}

int f1(struct T *t)
{
  if (t->s->y != 4) return 1;
  if (*t->p != 11) return 2;
  if (*t->c != 21) return 3;
  if (t->next->s->x != 5) return 4;
  if (t->next->p[1] != 14) return 5;
  t->s->y = 40;
  if (sv[1].y != 40) return 6;
  return 0;
}

int f2(int i)
{
  struct S *a[3];
  a[0] = &sv[0];
  a[1] = &sv[1];
  a[2] = &sv[2];
  if (a[i]->y != 4) return 10;
  a[i]->y = 44;
  if (sv[1].y != 44) return 11;
  if (a[i + 1]->x != 5) return 12;
  return 0;
}

int f3(struct T *t)
{
  if ((t->n <<= 1) != 6) return 20;
  if (t->n != 6) return 21;
  if ((t->n >>= 1) != 3) return 22;
  if (t->n != 3) return 23;
  if ((t->m >>= 1) != -4) return 24;
  if (t->m != -4) return 25;
  return 0;
}

int f4(struct T *t)
{
  char *r;
  r = t->c++;
  if (r != &cv[1] || t->c != &cv[2]) return 30;
  r = ++t->c;
  if (r != &cv[3] || t->c != &cv[3]) return 31;
  r = t->c--;
  if (r != &cv[3] || t->c != &cv[2]) return 32;
  r = --t->c;
  if (r != &cv[1] || t->c != &cv[1]) return 33;
  return 0;
}

int f5(struct T *t)
{
  char *c = t->c;
  int *q = t->p;
  if (*t->c++ != 21) return 40;
  if (*++t->c != 23) return 41;
  if (*t->c-- != 23) return 42;
  if (*--t->c != 21) return 43;
  if (*t->p++ != 11) return 44;
  if (*++t->p != 13) return 45;
  if (*t->p-- != 13) return 46;
  if (*--t->p != 11) return 47;
  if (*c++ != 21) return 48;
  if (*++c != 23) return 49;
  if (*q++ != 11) return 50;
  if (*--q != 11) return 51;
  return 0;
}

int main(void)
{
  int r;

  setup(); r = f1(&tv); if (r) return r;
  setup(); r = f2(1);   if (r) return r;
  setup(); r = f3(&tv); if (r) return r;
  setup(); r = f4(&tv); if (r) return r;
  setup(); r = f5(&tv); if (r) return r;

  return 0;
}
