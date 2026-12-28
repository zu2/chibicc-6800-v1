//
//	float sub: zero, Inf, NaN and subnormal operands
//

#include "common.h"

static const unsigned long values[11] = {
	0x00000000, 0x80000000,	// +0, -0
	0x7f800000, 0xff800000,	// +Inf, -Inf
	0x7fc00000,		// NaN
	0x3f800000, 0xbf800000,	// +1, -1
	0x00000001, 0x80000001,	// min subnormal
	0x007fffff, 0x807fffff	// max subnormal
};

// Rows and columns follow values[]. 0x7fc00000 means any NaN.
static const unsigned long expected[11][11] = {
	// +0
	{0x00000000, 0x00000000, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x80000001, 0x00000001, 0x807fffff, 0x007fffff},
	// -0
	{0x80000000, 0x00000000, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x80000001, 0x00000001, 0x807fffff, 0x007fffff},
	// +Inf
	{0x7f800000, 0x7f800000, 0x7fc00000, 0x7f800000, 0x7fc00000, 0x7f800000,
	 0x7f800000, 0x7f800000, 0x7f800000, 0x7f800000, 0x7f800000},
	// -Inf
	{0xff800000, 0xff800000, 0xff800000, 0x7fc00000, 0x7fc00000, 0xff800000,
	 0xff800000, 0xff800000, 0xff800000, 0xff800000, 0xff800000},
	// NaN
	{0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000,
	 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000},
	// +1
	{0x3f800000, 0x3f800000, 0xff800000, 0x7f800000, 0x7fc00000, 0x00000000,
	 0x40000000, 0x3f800000, 0x3f800000, 0x3f800000, 0x3f800000},
	// -1
	{0xbf800000, 0xbf800000, 0xff800000, 0x7f800000, 0x7fc00000, 0xc0000000,
	 0x00000000, 0xbf800000, 0xbf800000, 0xbf800000, 0xbf800000},
	// +min subnormal
	{0x00000001, 0x00000001, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x00000000, 0x00000002, 0x807ffffe, 0x00800000},
	// -min subnormal
	{0x80000001, 0x80000001, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x80000002, 0x00000000, 0x80800000, 0x007ffffe},
	// +max subnormal
	{0x007fffff, 0x007fffff, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x007ffffe, 0x00800000, 0x00000000, 0x00fffffe},
	// -max subnormal
	{0x807fffff, 0x807fffff, 0xff800000, 0x7f800000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0x80800000, 0x807ffffe, 0x80fffffe, 0x00000000},
};

float to_float(unsigned long x)
{
	return *((float *)&x);
}

int
cmpfl(float f, unsigned long g)
{
	unsigned long bits = *(unsigned long *)&f;

	if (g == 0x7fc00000) return (bits & 0x7fffffffUL) <= 0x7f800000UL;
	return bits != g;
}

float sub_tos(float a, unsigned long b)
{
	return a - to_float(b);
}

float sub_bx(float a, float b)
{
	return a - b;
}

int main(void)
{
	int i,j,n = 1;
	float a,b;

	for (i=0; i<11; ++i){
		for (j=0; j<11; ++j,++n){
			a = to_float(values[i]);
			b = to_float(values[j]);
			// X: 1-121
			if (cmpfl(a - b, expected[i][j])) return n;
			// TOS: 131-251
			if (cmpfl(sub_tos(a, values[j]), expected[i][j])) return n+130;
		}
	}

	// BX: 252-255
	if (cmpfl(sub_bx(to_float(0x80000000), to_float(0x00000000)),
		  0x80000000)) {
		return 252;
	}
	if (cmpfl(sub_bx(to_float(0x00000000), to_float(0x7f800000)),
		  0xff800000)) {
		return 253;
	}
	if (cmpfl(sub_bx(to_float(0x7f800000), to_float(0x7f800000)),
		  0x7fc00000)) {
		return 254;
	}
	if (cmpfl(sub_bx(to_float(0x007fffff), to_float(0x80000001)),
		  0x00800000)) {
		return 255;
	}

	return 0;
}
