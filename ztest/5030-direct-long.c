// checks long + - & | ^ when the operands are constant, local, global or behind a pointer

struct S { unsigned long v; };

unsigned long ga = 0x1122FFFFUL;
unsigned long gb = 0x01020001UL;
struct S sa = {0x1122FFFFUL};
struct S sb = {0x01020001UL};
struct S *pa = &sa;
struct S *pb = &sb;

unsigned long rsub_local(unsigned long x)
{
  return x - (gb & gb);
}

int main(void)
{
  unsigned long la = ga;
  unsigned long lb = gb;

  if (((ga & ga) + lb) != 0x12250000UL) return 10;
  if (((ga & ga) - lb) != 0x1020FFFEUL) return 11;
  if (((ga & ga) & lb) != 0x01020001UL) return 12;
  if (((ga & ga) | lb) != 0x1122FFFFUL) return 13;
  if (((ga & ga) ^ lb) != 0x1020FFFEUL) return 14;

  if (((ga & ga) + gb) != 0x12250000UL) return 20;
  if (((ga & ga) - gb) != 0x1020FFFEUL) return 21;
  if (((ga & ga) & gb) != 0x01020001UL) return 22;
  if (((ga & ga) | gb) != 0x1122FFFFUL) return 23;
  if (((ga & ga) ^ gb) != 0x1020FFFEUL) return 24;

  if (((ga & ga) + pb->v) != 0x12250000UL) return 30;
  if (((ga & ga) - pb->v) != 0x1020FFFEUL) return 31;
  if (((ga & ga) & pb->v) != 0x01020001UL) return 32;
  if (((ga & ga) | pb->v) != 0x1122FFFFUL) return 33;
  if (((ga & ga) ^ pb->v) != 0x1020FFFEUL) return 34;

  if ((pa->v + lb) != 0x12250000UL) return 40;
  if ((pa->v - lb) != 0x1020FFFEUL) return 41;
  if ((pa->v & lb) != 0x01020001UL) return 42;
  if ((pa->v | lb) != 0x1122FFFFUL) return 43;
  if ((pa->v ^ lb) != 0x1020FFFEUL) return 44;

  if ((pa->v + pb->v) != 0x12250000UL) return 50;
  if ((pa->v - pb->v) != 0x1020FFFEUL) return 51;
  if ((pa->v & pb->v) != 0x01020001UL) return 52;
  if ((pa->v | pb->v) != 0x1122FFFFUL) return 53;
  if ((pa->v ^ pb->v) != 0x1020FFFEUL) return 54;

  if ((la + pb->v) != 0x12250000UL) return 60;
  if ((la - pb->v) != 0x1020FFFEUL) return 61;
  if ((la & pb->v) != 0x01020001UL) return 62;
  if ((la | pb->v) != 0x1122FFFFUL) return 63;
  if ((la ^ pb->v) != 0x1020FFFEUL) return 64;

  if ((0x1122FFFFUL + lb) != 0x12250000UL) return 70;
  if ((0x1122FFFFUL - lb) != 0x1020FFFEUL) return 71;
  if ((0x1122FFFFUL & lb) != 0x01020001UL) return 72;
  if ((0x1122FFFFUL | lb) != 0x1122FFFFUL) return 73;
  if ((0x1122FFFFUL ^ lb) != 0x1020FFFEUL) return 74;

  if ((0x1122FFFFUL + gb) != 0x12250000UL) return 80;
  if ((0x1122FFFFUL - gb) != 0x1020FFFEUL) return 81;
  if ((0x1122FFFFUL & gb) != 0x01020001UL) return 82;
  if ((0x1122FFFFUL | gb) != 0x1122FFFFUL) return 83;
  if ((0x1122FFFFUL ^ gb) != 0x1020FFFEUL) return 84;

  if ((0x1122FFFFUL + pb->v) != 0x12250000UL) return 90;
  if ((0x1122FFFFUL - pb->v) != 0x1020FFFEUL) return 91;
  if ((0x1122FFFFUL & pb->v) != 0x01020001UL) return 92;
  if ((0x1122FFFFUL | pb->v) != 0x1122FFFFUL) return 93;
  if ((0x1122FFFFUL ^ pb->v) != 0x1020FFFEUL) return 94;

  if ((la + lb) != 0x12250000UL) return 100;
  if ((la - lb) != 0x1020FFFEUL) return 101;
  if ((la & lb) != 0x01020001UL) return 102;
  if ((la | lb) != 0x1122FFFFUL) return 103;
  if ((la ^ lb) != 0x1020FFFEUL) return 104;

  if ((la + gb) != 0x12250000UL) return 110;
  if ((la - gb) != 0x1020FFFEUL) return 111;
  if ((la & gb) != 0x01020001UL) return 112;
  if ((la | gb) != 0x1122FFFFUL) return 113;
  if ((la ^ gb) != 0x1020FFFEUL) return 114;

  if ((ga + lb) != 0x12250000UL) return 120;
  if ((ga - lb) != 0x1020FFFEUL) return 121;
  if ((ga & lb) != 0x01020001UL) return 122;
  if ((ga | lb) != 0x1122FFFFUL) return 123;
  if ((ga ^ lb) != 0x1020FFFEUL) return 124;

  if ((ga + gb) != 0x12250000UL) return 130;
  if ((ga - gb) != 0x1020FFFEUL) return 131;
  if ((ga & gb) != 0x01020001UL) return 132;
  if ((ga | gb) != 0x1122FFFFUL) return 133;
  if ((ga ^ gb) != 0x1020FFFEUL) return 134;

  if ((ga + pb->v) != 0x12250000UL) return 140;
  if ((ga - pb->v) != 0x1020FFFEUL) return 141;
  if ((ga & pb->v) != 0x01020001UL) return 142;
  if ((ga | pb->v) != 0x1122FFFFUL) return 143;
  if ((ga ^ pb->v) != 0x1020FFFEUL) return 144;

  if ((pa->v + gb) != 0x12250000UL) return 150;
  if ((pa->v - gb) != 0x1020FFFEUL) return 151;
  if ((pa->v & gb) != 0x01020001UL) return 152;
  if ((pa->v | gb) != 0x1122FFFFUL) return 153;
  if ((pa->v ^ gb) != 0x1020FFFEUL) return 154;

  if ((0x1122FFFFUL - (gb & gb)) != 0x1020FFFEUL) return 160;
  if ((la - (gb & gb)) != 0x1020FFFEUL) return 161;
  if ((gb - (ga & ga)) != 0xEFDF0002UL) return 162;
  if ((pb->v - (ga & ga)) != 0xEFDF0002UL) return 163;
  if (rsub_local(la) != 0x1020FFFEUL) return 164;

  return 0;
}
