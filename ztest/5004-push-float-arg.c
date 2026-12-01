// checks float arguments pushed on the stack straight from memory
// a, b and c use different stack slots, so a wrong offset shows up

struct S { int pad; float f; };

float gf = 4.5f;
float garr[3] = { 1.25f, 2.25f, 3.25f };
struct S gs = { 7, 6.5f };
int k;

float second(float a, float b, float c)
{
  return b;
}

float third(float a, float b, float c)
{
  return c;
}

float local0(float v)
{
  float x;
  x = v + 1.0f;
  k = 3;
  return second(0.5f, x, 9.0f);
}

float local2(float v)
{
  float x;
  float y;
  int i;
  x = v;
  y = v + 2.0f;
  i = 0;
  k = i;
  return third(x, 9.0f, y);
}

float param(float a, float b, float c)
{
  k = 4;
  return second(a, c, b);
}

float member(struct S *p)
{
  k = 5;
  return third(0.5f, 9.0f, p->f);
}

int main(void)
{
  if (local0(1.5f) != 2.5f) return 1;
  if (local2(1.5f) != 3.5f) return 3;
  if (param(1.0f, 2.0f, 3.0f) != 3.0f) return 4;
  if (member(&gs) != 6.5f) return 5;

  if (second(0.5f, gf, 9.0f) != 4.5f) return 10;
  if (third(0.5f, 9.0f, garr[2]) != 3.25f) return 12;
  if (third(0.5f, 9.0f, gs.f) != 6.5f) return 13;

  return 0;
}
