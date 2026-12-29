struct S {
  int x, y;
};

union U {
  struct S a, b;
};

struct T {
  union U u;
};

static union U g = {.a = {1, 2}, .b = {3, 4}, .a.x = 5};
static union U h = (union U){.b = {9, 10}};
int main(void)
{
  union U src = {.a = {6, 7}};
  struct T t = {.u = src, .u.a.x = 8};
  union U u = {.a = {1, 2}, .b = {3, 4}, .a.x = 5};
  if (g.a.x != 5 || g.a.y) return 1;
  if (h.b.x != 9 || h.b.y != 10) return 2;
  if (t.u.a.x != 8 || t.u.a.y != 7) return 3;
  if (u.a.x != 5 || u.a.y) return 4;
  return 0;
}
