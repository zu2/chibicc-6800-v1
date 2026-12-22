struct S {
  long m;
} a, b;

int calls;

struct S f(void)
{
  calls++;
  return a;
}

int main(void)
{
  struct S *p = &a;
  struct S (*fp)(void) = &f;
  int i = 1;

  a.m = 1;
  if (p->m != 1) return 1;
  p->m = 2;
  if (a.m++ != 2) return 2;
  if (++p->m != 4) return 3;
  if (&p->m != &a.m) return 4;
  if (&*fp != &f) return 5;

  a.m = 0x12345678L;
  b.m = 0x76543210L;
  if ((int)f().m != 0x5678) return 6;
  if (calls != 1) return 7;
  if ((unsigned char)f().m != 0x78) return 8;
  if (calls != 2) return 9;

  if ((int)(i ? a : b).m != 0x5678) return 10;
  i = 0;
  if ((unsigned char)(i ? a : b).m != 0x10) return 11;

  if ((int)(b = a).m != 0x5678) return 12;
  if (b.m != a.m) return 13;
  b.m = 0;
  if ((unsigned char)(b = a).m != 0x78) return 14;
  if (b.m != a.m) return 15;

#if 0
  // Must be rejected
  sizeof(f().m = 1);
  sizeof(++f().m);
  sizeof(f().m++);
  sizeof((a = b).m = 1);
  sizeof((i ? a : b).m = 1);
  sizeof(&f());
  sizeof(&f().m);
  sizeof(&(a = b));
  sizeof(&(i ? a : b));
  sizeof(&(i, f));
#endif

#if 0
  // Known bugs: still accepted
  sizeof((int)i = 1);
  sizeof(+i = 1);
  sizeof(&(int)i);
  sizeof(&+i);
#endif

  return 0;
}
