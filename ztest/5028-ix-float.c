// checks float and double members reached through a local pointer
// every result is compared with the same work done on other plain variables

struct F {
  float f;
  float g;
  double d;
  int i;
  struct F *next;
};

struct F f1;
struct F f2;

float gf = 1.5f;
float gzero = 0.0f;
int gi = 3;

int signbit(float x);
int isnan(float x);
int isinf(float x);
int isfinite(float x);
float copysignf(float x, float y);

float callee_f;
float callee_g;

void callee(float a, float b)
{
  callee_f = a;
  callee_g = b;
}

float ret_f(struct F *p)
{
  return p->f;
}

void init(struct F *p, float f, float g, double d)
{
  p->f = f;
  p->g = g;
  p->d = d;
  p->i = 4;
}

int main(void)
{
  struct F *p = &f1;
  struct F *n = &f2;
  float x;
  float y;
  double dx;
  int t;

  p->next = n;
  n->next = p;

  // reads and plain assignment
  init(p, 2.5f, -0.75f, 6.25);
  x = p->f;
  if (x != 2.5f) return 1;
  x = p->g;
  if (x != -0.75f) return 2;
  dx = p->d;
  if (dx != 6.25) return 3;
  if (ret_f(p) != 2.5f) return 4;
  p->f = gf;
  if (p->f != 1.5f) return 5;
  p->g = -gf;
  if (p->g != -1.5f) return 6;
  p->d = gf;
  if (p->d != 1.5) return 7;
  p->f = p->g;
  if (p->f != -1.5f) return 8;
  x = (p->f = 8.0f);
  if (x != 8.0f) return 9;

  // arithmetic
  init(p, 6.0f, 1.5f, 2.0);
  x = p->f + p->g;
  if (x != 7.5f) return 20;
  x = p->f - p->g;
  if (x != 4.5f) return 21;
  x = p->f * p->g;
  if (x != 9.0f) return 22;
  x = p->f / p->g;
  if (x != 4.0f) return 23;
  y = 0.5f;
  x = y + p->f;
  if (x != 6.5f) return 24;
  x = y - p->f;
  if (x != -5.5f) return 25;
  x = y * p->f;
  if (x != 3.0f) return 26;
  x = y / p->f;
  if (x != 0.5f / 6.0f) return 27;
  x = p->f + 1.0f;
  if (x != 7.0f) return 28;
  x = p->f * gf;
  if (x != 9.0f) return 29;
  x = -p->f;
  if (x != -6.0f) return 30;
  x = p->f + p->g * p->g;
  if (x != 8.25f) return 31;
  dx = p->d + p->d;
  if (dx != 4.0) return 32;
  dx = p->d * 3.0;
  if (dx != 6.0) return 33;

  // compound assignment
  init(p, 6.0f, 1.5f, 2.0);
  x = p->f; x += p->g; p->f += p->g;
  if (p->f != x) return 40;
  x = p->f; x -= p->g; p->f -= p->g;
  if (p->f != x) return 41;
  x = p->f; x *= p->g; p->f *= p->g;
  if (p->f != x) return 42;
  x = p->f; x /= p->g; p->f /= p->g;
  if (p->f != x) return 43;
  x = p->f; x += gf; p->f += gf;
  if (p->f != x) return 44;
  x = p->f; x *= 2.0f; p->f *= 2.0f;
  if (p->f != x) return 45;
  p->f++;
  if (p->f != x + 1.0f) return 46;
  p->f--;
  if (p->f != x) return 47;
  dx = p->d; dx += 0.5; p->d += 0.5;
  if (p->d != dx) return 48;
  p->d += p->f;
  if (p->d != dx + x) return 49;

  // conversions
  init(p, 6.5f, 1.5f, 2.5);
  t = (int)p->f;
  if (t != 6) return 60;
  p->f = gi;
  if (p->f != 3.0f) return 61;
  p->f = p->i;
  if (p->f != 4.0f) return 62;
  p->i = (int)p->d;
  if (p->i != 2) return 63;
  p->d = p->f;
  if (p->d != 4.0) return 64;
  p->f = p->d;
  if (p->f != 4.0f) return 65;
  x = p->i;
  if (x != 2.0f) return 66;

  // conditions
  init(p, 2.5f, 3.5f, 1.0);
  if (p->f < p->g) t = 1; else t = 2;
  if (t != 1) return 80;
  if (p->f > p->g) t = 1; else t = 2;
  if (t != 2) return 81;
  if (p->f <= p->g) t = 1; else t = 2;
  if (t != 1) return 82;
  if (p->f >= p->g) t = 1; else t = 2;
  if (t != 2) return 83;
  if (p->f == p->g) t = 1; else t = 2;
  if (t != 2) return 84;
  if (p->f != p->g) t = 1; else t = 2;
  if (t != 1) return 85;
  if (p->f == 2.5f) t = 1; else t = 2;
  if (t != 1) return 86;
  if (p->f < gf) t = 1; else t = 2;
  if (t != 2) return 87;
  if (gf < p->f) t = 1; else t = 2;
  if (t != 1) return 88;
  if (p->d > 0.5) t = 1; else t = 2;
  if (t != 1) return 89;
  p->f = 0.0f;
  if (p->f) t = 1; else t = 2;
  if (t != 2) return 90;
  if (!p->f) t = 1; else t = 2;
  if (t != 1) return 91;
  t = (p->g > 3.0f);
  if (t != 1) return 92;
  t = p->g > 3.0f ? 7 : 8;
  if (t != 7) return 93;
  if (p->g > 3.0f && p->d == 1.0) t = 1; else t = 2;
  if (t != 1) return 94;
  if (p->f > 1.0f || p->g < 1.0f) t = 1; else t = 2;
  if (t != 2) return 95;
  p->f = 3.0f;
  t = 0;
  while (p->f > 0.0f) {
    t++;
    p->f -= 1.0f;
  }
  if (t != 3) return 96;

  // function calls
  init(p, 9.0f, -2.0f, 1.0);
  callee(p->f, p->g);
  if (callee_f != 9.0f || callee_g != -2.0f) return 100;
  callee(p->g, p->f + p->g);
  if (callee_f != -2.0f || callee_g != 7.0f) return 101;
  x = ret_f(p) + 1.0f;
  if (x != 10.0f) return 102;

  // pointer chains
  init(p, 1.0f, 2.0f, 3.0);
  init(n, 11.0f, 12.0f, 13.0);
  x = p->next->f;
  if (x != 11.0f) return 110;
  x = p->next->next->g;
  if (x != 2.0f) return 111;
  p->next->f = 99.0f;
  if (n->f != 99.0f) return 112;
  p->next->f += gf;
  if (n->f != 100.5f) return 113;
  if (p->next->f > p->f) t = 1; else t = 2;
  if (t != 1) return 114;
  callee(p->next->f, p->next->g);
  if (callee_f != 100.5f || callee_g != 12.0f) return 115;

  // builtins
  p->f = -2.0f;
  p->g = 3.0f;
  t = signbit(p->f);
  if (t == 0) return 130;
  t = signbit(p->g);
  if (t != 0) return 131;
  if (signbit(p->f)) t = 1; else t = 2;
  if (t != 1) return 132;
  if (!signbit(p->g)) t = 1; else t = 2;
  if (t != 1) return 133;
  t = isnan(p->f);
  if (t != 0) return 134;
  if (isnan(p->f)) t = 1; else t = 2;
  if (t != 2) return 135;
  t = isinf(p->f);
  if (t != 0) return 136;
  if (isinf(p->g)) t = 1; else t = 2;
  if (t != 2) return 137;
  t = isfinite(p->f);
  if (t == 0) return 138;
  if (isfinite(p->g)) t = 1; else t = 2;
  if (t != 1) return 139;
  x = copysignf(p->g, p->f);
  if (x != -3.0f) return 140;
  x = copysignf(p->f, p->g);
  if (x != 2.0f) return 141;
  p->f = gzero / gzero;
  if (!isnan(p->f)) return 142;
  t = isnan(p->f);
  if (t == 0) return 143;
  if (isfinite(p->f)) return 144;
  p->g = 1.0f / gzero;
  if (!isinf(p->g)) return 145;
  t = isinf(p->g);
  if (t == 0) return 146;
  if (isfinite(p->g)) return 147;
  if (p->f == p->f) return 148;
  p->g = 2.0f;
  t = 0;
  if (!isfinite(p->g)) t = 1;
  if (t != 0) return 150;
  t = 0;
  if (isfinite(p->g) || gi) t = 1;
  if (t != 1) return 151;
  p->g = 1.0f / gzero;
  t = 0;
  if (!isfinite(p->g)) t = 1;
  if (t != 1) return 152;
  p->g = 1.0f / gzero;
  if (!(p->g > 1000.0f)) return 149;

  return 0;
}
