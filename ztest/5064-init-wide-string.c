static unsigned short u[] = u"A\u1234";
static unsigned long w[] = U"A\U00012345";

struct S {
  unsigned short u[4];
  unsigned long w[4];
};

static struct S g = {.u = u"AB", .u[1] = 0x1234,
                     .w = U"CD", .w[1] = 0x12345};

int main(void)
{
  unsigned short a[] = u"A\u1234";
  unsigned long b[] = U"A\U00012345";
  struct S s = {.u = u"AB", .u[1] = 0x1234,
                .w = U"CD", .w[1] = 0x12345};
  if (sizeof(u) != 6 || u[0] != 'A' || u[1] != 0x1234 || u[2]) return 1;
  if (sizeof(w) != 12 || w[0] != 'A' || w[1] != 0x12345 || w[2]) return 2;
  if (sizeof(a) != 6 || a[0] != 'A' || a[1] != 0x1234 || a[2]) return 3;
  if (sizeof(b) != 12 || b[0] != 'A' || b[1] != 0x12345 || b[2]) return 4;
  if (g.u[0] != 'A' || g.u[1] != 0x1234 || g.u[3]) return 5;
  if (g.w[0] != 'C' || g.w[1] != 0x12345 || g.w[3]) return 6;
  if (s.u[0] != 'A' || s.u[1] != 0x1234 || s.u[3]) return 7;
  if (s.w[0] != 'C' || s.w[1] != 0x12345 || s.w[3]) return 8;
  return 0;
}
