// checks two byte copies through pointers, p->a = q->b; p->c = q->a;
// the second copy must read the byte after the first copy wrote it

struct s { char a, b, c; };
char g;

int f(struct s *p, struct s *q, char *r)
{
  g = *r;
  p->a = q->b;
  p->c = q->a;
  return p->c;
}

int h(struct s *p, struct s *q, char *r)
{
  char t;
  g = *r;
  p->a = q->b;
  t = (p->c = q->a);
  return t;
}

int main(void)
{
  struct s v, w;
  char z = 9;

  // p and q point to the same struct
  v.a = 1; v.b = 2; v.c = 3;
  if (f(&v, &v, &z) != 2) return 1;

  // the value of the second assignment
  v.a = 1; v.b = 2; v.c = 3;
  w.a = 4; w.b = 5; w.c = 6;
  if (h(&v, &w, &z) != 4) return 2;

  return 0;
}
