// checks ++c and --c of a char used as a condition
// the target is a global, a pointed char, and a member

struct s { char a; char b; };

char c;
unsigned char uc;
char *p;
struct s st;
struct s *sp;
int n;

int main(void)
{
  int k;

  c = -1;
  if (++c) return 1;
  if (c != 0) return 2;
  if (!++c) return 3;
  if (c != 1) return 4;
  if (--c) return 5;
  if (!--c) return 6;
  if (c != -1) return 7;

  uc = 255;
  if (++uc) return 10;
  if (uc != 0) return 11;
  if (!--uc) return 12;
  if (uc != 255) return 13;

  c = 3;
  k = 0;
  while (--c) k++;
  if (k != 2) return 20;
  if (c != 0) return 21;

  p = &c;
  c = 1;
  if (--*p) return 30;
  if (!--*p) return 31;
  if (c != -1) return 32;
  if (++*p) return 33;
  if (c != 0) return 34;

  sp = &st;
  st.a = 5;
  st.b = -1;
  if (++sp->b) return 40;
  if (!++sp->b) return 41;
  if (st.b != 1 || st.a != 5) return 42;

  c = -1;
  n = 1;
  if (++c && n) return 50;
  if (!(++c || n)) return 51;
  if (c != 1) return 52;
  if (--c || !n) return 53;
  if (c != 0) return 54;

  return 0;
}
