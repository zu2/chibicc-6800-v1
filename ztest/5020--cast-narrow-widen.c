struct S { short s; long l; };
struct S gs;
short gi;
unsigned short gui;
long gl;
unsigned char guc;
signed char gsc;
_Bool gb;
short result;
float gf;
void *gp;

static void load_ext(void)
{
  result = (short)(unsigned char)gi;
}

static void load_ix(short *p)
{
  result = (short)(unsigned char)*p;
}

static unsigned short add_ext(unsigned short x)
{
  return x + (unsigned char)gi;
}

static unsigned short add_ix(unsigned short x, short *p)
{
  return x + (unsigned char)*p;
}

static unsigned short sub_ext(unsigned short x)
{
  return x - (unsigned char)gi;
}

static unsigned short xor_ix(unsigned short x, short *p)
{
  return x ^ (unsigned char)*p;
}

static unsigned short load_unsigned(short *p)
{
  return (unsigned short)(unsigned char)*p;
}

static void *load_pointer(void)
{
  return (void *)(unsigned char)gi;
}

static short load_bool(_Bool *p)
{
  return (short)*p;
}

static void add_short_to_byte(unsigned char *p)
{
  *p += gi;
}

static void xor_long_into_byte(unsigned char *p)
{
  *p ^= gl;
}

int main(void)
{
  short local;
  short values[2] = { 0x12fe, 0x3401 };
  short *p = values;
  unsigned char byte;

  gi = 0x1234;
  load_ext();
  if (result != 0x34) return 1;
  load_ix(&gi);
  if (result != 0x34) return 2;
  if (add_ext(0x12f0) != 0x1324) return 3;
  if (add_ix(0x12f0, &gi) != 0x1324) return 4;
  if (load_pointer() != (void *)0x34) return 5;
  if (load_unsigned(p++) != 254 || p != values + 1) return 6;
  if ((short)(unsigned char)*p++ != 1 || p != values + 2) return 7;
  local = 0x12fe;
  if ((short)(unsigned char)local != 254) return 8;
  if (sub_ext(0x1200) != 0x11cc) return 9;

  gs.s = -2;
  if ((short)(unsigned char)gs.s != 254) return 10;
  if ((short)(signed char)gs.s != -2) return 11;
  gs.l = 0x12345678L;
  if ((unsigned char)gs.l != 0x78) return 12;
  if ((unsigned char)(short)gs.l != 0x78) return 13;
  if ((short)gs.l != 0x5678) return 14;
  gl = gs.l;
  if ((unsigned char)gl != 0x78) return 15;
  if (xor_ix(0x1234, &gs.s) != 0x12ca) return 16;

  guc = 0xfe;
  gsc = -2;
  if ((short)guc != 254) return 20;
  if ((short)gsc != -2) return 21;

  gi = 0x100;
  if ((unsigned char)(_Bool)gi != 1) return 30;
  gl = 0x10000L;
  if ((_Bool)gl != 1) return 31;
  gi = 0;
  if ((_Bool)gi != 0) return 32;
  gb = 1;
  if ((short)gb != 1 || load_bool(&gb) != 1) return 33;
  gb = 0;
  if ((short)gb != 0 || load_bool(&gb) != 0) return 34;

  gf = 0.0f;
  if ((_Bool)gf != 0) return 40;
  gf = 0.25f;
  if ((_Bool)gf != 1) return 41;
  gf = -0.25f;
  if ((unsigned char)(_Bool)gf != 1) return 42;
  gf = 256.0f;
  if ((_Bool)gf != 1) return 43;
  if ((short)(_Bool)gf != 1) return 44;

  byte = 0xf0;
  gi = 0x1234;
  add_short_to_byte(&byte);
  if (byte != 0x24) return 50;
  gl = 0x12345678L;
  xor_long_into_byte(&byte);
  if (byte != 0x5c) return 51;

  gl = 65537L;
  if ((float)gl != 65537.0f) return 60;
  gl = -65537L;
  if ((float)gl != -65537.0f) return 61;
  gf = 65537.75f;
  if ((long)gf != 65537L) return 62;
  gf = -65537.75f;
  if ((long)gf != -65537L) return 63;

  gi = -2;
  if ((unsigned short)gi != 0xfffeU) return 70;
  if ((unsigned char)gsc != 254) return 71;
  gi = 0x1234;
  if ((short)(unsigned short)(unsigned char)gi != 0x34) return 72;

  gsc = -2;
  guc = 0xfe;
  if ((short)(unsigned char)gsc != 254) return 73;
  if ((short)(signed char)guc != -2) return 74;
  gi = -2;
  gui = 0xfffeU;
  if ((long)(unsigned short)gi != 65534L) return 75;
  if ((long)(short)gui != -2L) return 76;

  if (sizeof(void *) == sizeof(unsigned int)) {
    gui = 0x8123U;
    gp = (void *)(unsigned int)gui;
    if ((unsigned int)gp != 0x8123U) return 80;
    if ((short)(int)gp != -32477) return 81;
    gp = &gi;
    if ((void *)(unsigned int)gp != &gi) return 82;
    gi = 0x1234;
    if (*(short *)(unsigned int)gp != 0x1234) return 83;
  }

  local = 0x1234;
  result = (short)(unsigned char)local;
  if (result != 0x34) return 84;

  if (sizeof(void *) == sizeof(unsigned short)) {
    unsigned short addr = (unsigned short)&local;
    gui = (unsigned short)(unsigned char)(unsigned short)&local;
    if (gui != (addr & 0xff)) return 85;
  }

  return 0;
}

