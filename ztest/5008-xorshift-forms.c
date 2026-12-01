// checks xorshift written in the usual ways
// each step stores a long and the next step reads the same long again

#ifndef U32
#define U32 unsigned long
#endif

struct st32 { U32 a; };
struct st128 { U32 x[4]; };

U32 wiki(struct st32 *state)
{
  U32 x = state->a;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return state->a = x;
}

U32 riot(U32 *state)
{
  U32 x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

static U32 gstate;

U32 global(void)
{
  gstate ^= (gstate << 13);
  gstate ^= (gstate >> 17);
  gstate ^= (gstate << 5);
  return gstate;
}

static U32 rndv;

U32 assign(void)
{
  rndv = rndv ^ (rndv << 13);
  rndv = rndv ^ (rndv >> 17);
  rndv = rndv ^ (rndv << 5);
  return rndv;
}

U32 xor128(struct st128 *state)
{
  U32 t = state->x[3];
  U32 s = state->x[0];
  state->x[3] = state->x[2];
  state->x[2] = state->x[1];
  state->x[1] = s;
  t ^= t << 11;
  t ^= t >> 8;
  return state->x[0] = t ^ s ^ (s >> 19);
}

// expected values come from the same code with uint32_t on another compiler
U32 want[3] = { 0x2b1f4d63UL, 0x94dacb7aUL, 0x7b0859a0UL };
U32 want128[3] = { 0x4ac69646UL, 0xc487c338UL, 0x03759330UL };

int main(void)
{
  struct st32 s32;
  U32 r;
  struct st128 s128;
  int i;

  s32.a = 2463534242UL;
  for (i = 0; i < 3; i++)
    if (wiki(&s32) != want[i]) return 1 + i;

  r = 2463534242UL;
  for (i = 0; i < 3; i++)
    if (riot(&r) != want[i]) return 10 + i;

  gstate = 2463534242UL;
  for (i = 0; i < 3; i++)
    if (global() != want[i]) return 20 + i;

  rndv = 2463534242UL;
  for (i = 0; i < 3; i++)
    if (assign() != want[i]) return 30 + i;

  s128.x[0] = 123456789UL;
  s128.x[1] = 362436069UL;
  s128.x[2] = 521288629UL;
  s128.x[3] = 88675123UL;
  for (i = 0; i < 3; i++)
    if (xor128(&s128) != want128[i]) return 40 + i;

  return 0;
}
