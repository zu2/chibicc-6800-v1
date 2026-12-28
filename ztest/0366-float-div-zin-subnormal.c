//
//	float div: zero, Inf, NaN and subnormal operands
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
	{0x7fc00000, 0x7fc00000, 0x00000000, 0x80000000, 0x7fc00000, 0x00000000,
	 0x80000000, 0x00000000, 0x80000000, 0x00000000, 0x80000000},
	// -0
	{0x7fc00000, 0x7fc00000, 0x80000000, 0x00000000, 0x7fc00000, 0x80000000,
	 0x00000000, 0x80000000, 0x00000000, 0x80000000, 0x00000000},
	// +Inf
	{0x7f800000, 0xff800000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7f800000,
	 0xff800000, 0x7f800000, 0xff800000, 0x7f800000, 0xff800000},
	// -Inf
	{0xff800000, 0x7f800000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0xff800000,
	 0x7f800000, 0xff800000, 0x7f800000, 0xff800000, 0x7f800000},
	// NaN
	{0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000,
	 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000, 0x7fc00000},
	// +1
	{0x7f800000, 0xff800000, 0x00000000, 0x80000000, 0x7fc00000, 0x3f800000,
	 0xbf800000, 0x7f800000, 0xff800000, 0x7e800001, 0xfe800001},
	// -1
	{0xff800000, 0x7f800000, 0x80000000, 0x00000000, 0x7fc00000, 0xbf800000,
	 0x3f800000, 0xff800000, 0x7f800000, 0xfe800001, 0x7e800001},
	// +min subnormal
	{0x7f800000, 0xff800000, 0x00000000, 0x80000000, 0x7fc00000, 0x00000001,
	 0x80000001, 0x3f800000, 0xbf800000, 0x34000001, 0xb4000001},
	// -min subnormal
	{0xff800000, 0x7f800000, 0x80000000, 0x00000000, 0x7fc00000, 0x80000001,
	 0x00000001, 0xbf800000, 0x3f800000, 0xb4000001, 0x34000001},
	// +max subnormal
	{0x7f800000, 0xff800000, 0x00000000, 0x80000000, 0x7fc00000, 0x007fffff,
	 0x807fffff, 0x4afffffe, 0xcafffffe, 0x3f800000, 0xbf800000},
	// -max subnormal
	{0xff800000, 0x7f800000, 0x80000000, 0x00000000, 0x7fc00000, 0x807fffff,
	 0x007fffff, 0xcafffffe, 0x4afffffe, 0xbf800000, 0x3f800000},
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

float div_tos(float a, unsigned long b)
{
	return a / to_float(b);
}

float div_bx(float a, float b)
{
	return a / b;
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
			if (cmpfl(a / b, expected[i][j])) return n;
			// TOS: 131-251
			if (cmpfl(div_tos(a, values[j]), expected[i][j])) return n+130;
		}
	}

	// BX: 252-255
	if (cmpfl(div_bx(to_float(0x00000000), to_float(0x00000000)),
		  0x7fc00000)) {
		return 252;
	}
	if (cmpfl(div_bx(to_float(0x7f800000), to_float(0x80000000)),
		  0xff800000)) {
		return 253;
	}
	if (cmpfl(div_bx(to_float(0x3f800000), to_float(0x80000000)),
		  0xff800000)) {
		return 254;
	}
	if (cmpfl(div_bx(to_float(0x00000001), to_float(0x807fffff)),
		  0xb4000001)) {
		return 255;
	}

	return 0;
}
