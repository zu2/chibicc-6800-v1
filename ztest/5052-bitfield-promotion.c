struct S {
  unsigned int a : 3;
} s;

int main(void)
{
  s.a = 0;
  if (~s.a >= 0) return 1;
  if (~(unsigned int)(long)s.a < 0) return 2;
  if ((int)s.a - 1 >= 0) return 3;

#if 0
  // new_cast() drops (unsigned int).
  if (~(unsigned int)s.a < 0) return 4;

  // Usual arithmetic conversions miss bit-field promotion.
  if (!(s.a - 1 < 0)) return 5;
#endif

  s.a = 7;
  if (~s.a != -8) return 6;
  if ((int)s.a - 1 != 6) return 7;
  return 0;
}
