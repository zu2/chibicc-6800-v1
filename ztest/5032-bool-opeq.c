// checks op= on _Bool with a left side that has a side effect
// every result is compared with the same work done on plain variables

struct S {
  char c;
  _Bool b;
};

_Bool ab[2];
struct S st[2];
int ix;
int b;
int e;
int k;
int r;

signed char rc[] = { -128, -1, 0, 1, 2, 127 };
int ri[] = { -32768, -256, -2, -1, 0, 1, 2, 255, 256, 32767 };
unsigned ru[] = { 0, 1, 2, 255, 256, 32768, 65534, 65535 };
long rl[] = { -2147483647L, -65536L, -65535L, -2L, -1L, 0L, 1L, 2L, 65535L, 65536L, 100000L, 2147483647L };
signed char rcn[] = { -128, -1, 1, 2, 127 };
int rin[] = { -32768, -256, -2, -1, 1, 2, 255, 256, 32767 };
unsigned run[] = { 1, 2, 255, 256, 32768, 65534, 65535 };
long rln[] = { -2147483647L, -65536L, -65535L, -2L, -1L, 1L, 2L, 65535L, 65536L, 100000L, 2147483647L };
int rs[] = { 0, 1, 2, 7, 8, 14 };
long rls[] = { 0L, 1L, 2L, 7L, 8L, 14L };

_Bool *pf(void)
{
  ix++;
  return &ab[0];
}

#define LOOP(code, elem, lhs, op, eop, ty, arr, n) \
  for (k = 0; k < n; k++) { \
    for (b = 0; b < 2; b++) { \
      elem = b; \
      ix = 0; \
      lhs op arr[k]; \
      e = ((ty)b eop arr[k]) != 0; \
      if (ix != 1 || elem != e) return code; \
    } \
  }

#define LOOPV(code, elem, lhs, op, eop, ty, arr, n) \
  for (k = 0; k < n; k++) { \
    for (b = 0; b < 2; b++) { \
      elem = b; \
      ix = 0; \
      r = (lhs op arr[k]); \
      e = ((ty)b eop arr[k]) != 0; \
      if (ix != 1 || elem != e || r != e) return code; \
    } \
  }

#define LOOPC(code, elem, lhs, op, eop, n) \
  for (b = 0; b < 2; b++) { \
    elem = b; \
    ix = 0; \
    lhs op n; \
    e = ((int)b eop n) != 0; \
    if (ix != 1 || elem != e) return code; \
  }

#define LOOPCV(code, elem, lhs, op, eop, n) \
  for (b = 0; b < 2; b++) { \
    elem = b; \
    ix = 0; \
    r = (lhs op n); \
    e = ((int)b eop n) != 0; \
    if (ix != 1 || elem != e || r != e) return code; \
  }

int main(void)
{
  LOOP(1, ab[0], ab[ix++], +=, +, int, rc, 6)
  LOOP(2, ab[0], *pf(), +=, +, int, rc, 6)
  LOOP(3, st[0].b, st[ix++].b, +=, +, int, rc, 6)
  LOOP(4, ab[0], ab[ix++], +=, +, int, ri, 10)
  LOOP(5, ab[0], *pf(), +=, +, int, ri, 10)
  LOOP(6, st[0].b, st[ix++].b, +=, +, int, ri, 10)
  LOOP(7, ab[0], ab[ix++], +=, +, unsigned, ru, 8)
  LOOP(8, ab[0], *pf(), +=, +, unsigned, ru, 8)
  LOOP(9, st[0].b, st[ix++].b, +=, +, unsigned, ru, 8)
  LOOP(10, ab[0], ab[ix++], +=, +, long, rl, 12)
  LOOP(11, ab[0], *pf(), +=, +, long, rl, 12)
  LOOP(12, st[0].b, st[ix++].b, +=, +, long, rl, 12)

  LOOP(13, ab[0], ab[ix++], -=, -, int, rc, 6)
  LOOP(14, ab[0], *pf(), -=, -, int, rc, 6)
  LOOP(15, st[0].b, st[ix++].b, -=, -, int, rc, 6)
  LOOP(16, ab[0], ab[ix++], -=, -, int, ri, 10)
  LOOP(17, ab[0], *pf(), -=, -, int, ri, 10)
  LOOP(18, st[0].b, st[ix++].b, -=, -, int, ri, 10)
  LOOP(19, ab[0], ab[ix++], -=, -, unsigned, ru, 8)
  LOOP(20, ab[0], *pf(), -=, -, unsigned, ru, 8)
  LOOP(21, st[0].b, st[ix++].b, -=, -, unsigned, ru, 8)
  LOOP(22, ab[0], ab[ix++], -=, -, long, rl, 12)
  LOOP(23, ab[0], *pf(), -=, -, long, rl, 12)
  LOOP(24, st[0].b, st[ix++].b, -=, -, long, rl, 12)

  LOOP(25, ab[0], ab[ix++], *=, *, int, rc, 6)
  LOOP(26, ab[0], *pf(), *=, *, int, rc, 6)
  LOOP(27, st[0].b, st[ix++].b, *=, *, int, rc, 6)
  LOOP(28, ab[0], ab[ix++], *=, *, int, ri, 10)
  LOOP(29, ab[0], *pf(), *=, *, int, ri, 10)
  LOOP(30, st[0].b, st[ix++].b, *=, *, int, ri, 10)
  LOOP(31, ab[0], ab[ix++], *=, *, unsigned, ru, 8)
  LOOP(32, ab[0], *pf(), *=, *, unsigned, ru, 8)
  LOOP(33, st[0].b, st[ix++].b, *=, *, unsigned, ru, 8)
  LOOP(34, ab[0], ab[ix++], *=, *, long, rl, 12)
  LOOP(35, ab[0], *pf(), *=, *, long, rl, 12)
  LOOP(36, st[0].b, st[ix++].b, *=, *, long, rl, 12)

  LOOP(37, ab[0], ab[ix++], /=, /, int, rcn, 5)
  LOOP(38, ab[0], *pf(), /=, /, int, rcn, 5)
  LOOP(39, st[0].b, st[ix++].b, /=, /, int, rcn, 5)
  LOOP(40, ab[0], ab[ix++], /=, /, int, rin, 9)
  LOOP(41, ab[0], *pf(), /=, /, int, rin, 9)
  LOOP(42, st[0].b, st[ix++].b, /=, /, int, rin, 9)
  LOOP(43, ab[0], ab[ix++], /=, /, unsigned, run, 7)
  LOOP(44, ab[0], *pf(), /=, /, unsigned, run, 7)
  LOOP(45, st[0].b, st[ix++].b, /=, /, unsigned, run, 7)
  LOOP(46, ab[0], ab[ix++], /=, /, long, rln, 11)
  LOOP(47, ab[0], *pf(), /=, /, long, rln, 11)
  LOOP(48, st[0].b, st[ix++].b, /=, /, long, rln, 11)

  LOOP(49, ab[0], ab[ix++], %=, %, int, rcn, 5)
  LOOP(50, ab[0], *pf(), %=, %, int, rcn, 5)
  LOOP(51, st[0].b, st[ix++].b, %=, %, int, rcn, 5)
  LOOP(52, ab[0], ab[ix++], %=, %, int, rin, 9)
  LOOP(53, ab[0], *pf(), %=, %, int, rin, 9)
  LOOP(54, st[0].b, st[ix++].b, %=, %, int, rin, 9)
  LOOP(55, ab[0], ab[ix++], %=, %, unsigned, run, 7)
  LOOP(56, ab[0], *pf(), %=, %, unsigned, run, 7)
  LOOP(57, st[0].b, st[ix++].b, %=, %, unsigned, run, 7)
  LOOP(58, ab[0], ab[ix++], %=, %, long, rln, 11)
  LOOP(59, ab[0], *pf(), %=, %, long, rln, 11)
  LOOP(60, st[0].b, st[ix++].b, %=, %, long, rln, 11)

  LOOP(61, ab[0], ab[ix++], &=, &, int, rc, 6)
  LOOP(62, ab[0], *pf(), &=, &, int, rc, 6)
  LOOP(63, st[0].b, st[ix++].b, &=, &, int, rc, 6)
  LOOP(64, ab[0], ab[ix++], &=, &, int, ri, 10)
  LOOP(65, ab[0], *pf(), &=, &, int, ri, 10)
  LOOP(66, st[0].b, st[ix++].b, &=, &, int, ri, 10)
  LOOP(67, ab[0], ab[ix++], &=, &, unsigned, ru, 8)
  LOOP(68, ab[0], *pf(), &=, &, unsigned, ru, 8)
  LOOP(69, st[0].b, st[ix++].b, &=, &, unsigned, ru, 8)
  LOOP(70, ab[0], ab[ix++], &=, &, long, rl, 12)
  LOOP(71, ab[0], *pf(), &=, &, long, rl, 12)
  LOOP(72, st[0].b, st[ix++].b, &=, &, long, rl, 12)

  LOOP(73, ab[0], ab[ix++], |=, |, int, rc, 6)
  LOOP(74, ab[0], *pf(), |=, |, int, rc, 6)
  LOOP(75, st[0].b, st[ix++].b, |=, |, int, rc, 6)
  LOOP(76, ab[0], ab[ix++], |=, |, int, ri, 10)
  LOOP(77, ab[0], *pf(), |=, |, int, ri, 10)
  LOOP(78, st[0].b, st[ix++].b, |=, |, int, ri, 10)
  LOOP(79, ab[0], ab[ix++], |=, |, unsigned, ru, 8)
  LOOP(80, ab[0], *pf(), |=, |, unsigned, ru, 8)
  LOOP(81, st[0].b, st[ix++].b, |=, |, unsigned, ru, 8)
  LOOP(82, ab[0], ab[ix++], |=, |, long, rl, 12)
  LOOP(83, ab[0], *pf(), |=, |, long, rl, 12)
  LOOP(84, st[0].b, st[ix++].b, |=, |, long, rl, 12)

  LOOP(85, ab[0], ab[ix++], ^=, ^, int, rc, 6)
  LOOP(86, ab[0], *pf(), ^=, ^, int, rc, 6)
  LOOP(87, st[0].b, st[ix++].b, ^=, ^, int, rc, 6)
  LOOP(88, ab[0], ab[ix++], ^=, ^, int, ri, 10)
  LOOP(89, ab[0], *pf(), ^=, ^, int, ri, 10)
  LOOP(90, st[0].b, st[ix++].b, ^=, ^, int, ri, 10)
  LOOP(91, ab[0], ab[ix++], ^=, ^, unsigned, ru, 8)
  LOOP(92, ab[0], *pf(), ^=, ^, unsigned, ru, 8)
  LOOP(93, st[0].b, st[ix++].b, ^=, ^, unsigned, ru, 8)
  LOOP(94, ab[0], ab[ix++], ^=, ^, long, rl, 12)
  LOOP(95, ab[0], *pf(), ^=, ^, long, rl, 12)
  LOOP(96, st[0].b, st[ix++].b, ^=, ^, long, rl, 12)

  LOOP(97, ab[0], ab[ix++], <<=, <<, int, rs, 6)
  LOOP(98, ab[0], *pf(), <<=, <<, int, rs, 6)
  LOOP(99, st[0].b, st[ix++].b, <<=, <<, int, rs, 6)
  LOOP(100, ab[0], ab[ix++], <<=, <<, long, rls, 6)
  LOOP(101, ab[0], *pf(), <<=, <<, long, rls, 6)
  LOOP(102, st[0].b, st[ix++].b, <<=, <<, long, rls, 6)

  LOOP(103, ab[0], ab[ix++], >>=, >>, int, rs, 6)
  LOOP(104, ab[0], *pf(), >>=, >>, int, rs, 6)
  LOOP(105, st[0].b, st[ix++].b, >>=, >>, int, rs, 6)
  LOOP(106, ab[0], ab[ix++], >>=, >>, long, rls, 6)
  LOOP(107, ab[0], *pf(), >>=, >>, long, rls, 6)
  LOOP(108, st[0].b, st[ix++].b, >>=, >>, long, rls, 6)

  LOOPV(109, ab[0], ab[ix++], +=, +, int, ri, 10)
  LOOPV(110, ab[0], ab[ix++], +=, +, long, rl, 12)
  LOOPV(111, ab[0], ab[ix++], -=, -, int, ri, 10)
  LOOPV(112, ab[0], ab[ix++], -=, -, long, rl, 12)
  LOOPV(113, ab[0], ab[ix++], *=, *, int, ri, 10)
  LOOPV(114, ab[0], ab[ix++], *=, *, long, rl, 12)
  LOOPV(115, ab[0], ab[ix++], /=, /, int, rin, 9)
  LOOPV(116, ab[0], ab[ix++], /=, /, long, rln, 11)
  LOOPV(117, ab[0], ab[ix++], %=, %, int, rin, 9)
  LOOPV(118, ab[0], ab[ix++], %=, %, long, rln, 11)
  LOOPV(119, ab[0], ab[ix++], &=, &, int, ri, 10)
  LOOPV(120, ab[0], ab[ix++], &=, &, long, rl, 12)
  LOOPV(121, ab[0], ab[ix++], |=, |, int, ri, 10)
  LOOPV(122, ab[0], ab[ix++], |=, |, long, rl, 12)
  LOOPV(123, ab[0], ab[ix++], ^=, ^, int, ri, 10)
  LOOPV(124, ab[0], ab[ix++], ^=, ^, long, rl, 12)
  LOOPV(125, ab[0], ab[ix++], <<=, <<, int, rs, 6)
  LOOPV(126, ab[0], ab[ix++], <<=, <<, long, rls, 6)
  LOOPV(127, ab[0], ab[ix++], >>=, >>, int, rs, 6)
  LOOPV(128, ab[0], ab[ix++], >>=, >>, long, rls, 6)

  LOOPC(129, ab[0], ab[ix++], <<=, <<, 0)
  LOOPC(130, ab[0], *pf(), <<=, <<, 0)
  LOOPC(131, st[0].b, st[ix++].b, <<=, <<, 0)
  LOOPC(132, ab[0], ab[ix++], <<=, <<, 1)
  LOOPC(133, ab[0], *pf(), <<=, <<, 1)
  LOOPC(134, st[0].b, st[ix++].b, <<=, <<, 1)
  LOOPC(135, ab[0], ab[ix++], <<=, <<, 2)
  LOOPC(136, ab[0], *pf(), <<=, <<, 2)
  LOOPC(137, st[0].b, st[ix++].b, <<=, <<, 2)
  LOOPC(138, ab[0], ab[ix++], <<=, <<, 7)
  LOOPC(139, ab[0], *pf(), <<=, <<, 7)
  LOOPC(140, st[0].b, st[ix++].b, <<=, <<, 7)
  LOOPC(141, ab[0], ab[ix++], <<=, <<, 8)
  LOOPC(142, ab[0], *pf(), <<=, <<, 8)
  LOOPC(143, st[0].b, st[ix++].b, <<=, <<, 8)
  LOOPC(144, ab[0], ab[ix++], <<=, <<, 14)
  LOOPC(145, ab[0], *pf(), <<=, <<, 14)
  LOOPC(146, st[0].b, st[ix++].b, <<=, <<, 14)

  LOOPC(147, ab[0], ab[ix++], >>=, >>, 0)
  LOOPC(148, ab[0], *pf(), >>=, >>, 0)
  LOOPC(149, st[0].b, st[ix++].b, >>=, >>, 0)
  LOOPC(150, ab[0], ab[ix++], >>=, >>, 1)
  LOOPC(151, ab[0], *pf(), >>=, >>, 1)
  LOOPC(152, st[0].b, st[ix++].b, >>=, >>, 1)
  LOOPC(153, ab[0], ab[ix++], >>=, >>, 2)
  LOOPC(154, ab[0], *pf(), >>=, >>, 2)
  LOOPC(155, st[0].b, st[ix++].b, >>=, >>, 2)
  LOOPC(156, ab[0], ab[ix++], >>=, >>, 7)
  LOOPC(157, ab[0], *pf(), >>=, >>, 7)
  LOOPC(158, st[0].b, st[ix++].b, >>=, >>, 7)
  LOOPC(159, ab[0], ab[ix++], >>=, >>, 8)
  LOOPC(160, ab[0], *pf(), >>=, >>, 8)
  LOOPC(161, st[0].b, st[ix++].b, >>=, >>, 8)
  LOOPC(162, ab[0], ab[ix++], >>=, >>, 14)
  LOOPC(163, ab[0], *pf(), >>=, >>, 14)
  LOOPC(164, st[0].b, st[ix++].b, >>=, >>, 14)

  LOOPCV(165, ab[0], ab[ix++], <<=, <<, 0)
  LOOPCV(166, ab[0], ab[ix++], <<=, <<, 1)
  LOOPCV(167, ab[0], ab[ix++], <<=, <<, 2)
  LOOPCV(168, ab[0], ab[ix++], <<=, <<, 7)
  LOOPCV(169, ab[0], ab[ix++], <<=, <<, 8)
  LOOPCV(170, ab[0], ab[ix++], <<=, <<, 14)
  LOOPCV(171, ab[0], ab[ix++], >>=, >>, 0)
  LOOPCV(172, ab[0], ab[ix++], >>=, >>, 1)
  LOOPCV(173, ab[0], ab[ix++], >>=, >>, 2)
  LOOPCV(174, ab[0], ab[ix++], >>=, >>, 7)
  LOOPCV(175, ab[0], ab[ix++], >>=, >>, 8)
  LOOPCV(176, ab[0], ab[ix++], >>=, >>, 14)

  return 0;
}
