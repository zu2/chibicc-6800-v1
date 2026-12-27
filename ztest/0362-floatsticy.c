#include "common.h"

int
cmpfl(float f, unsigned long g)
{
	int i;
	unsigned char *p = (unsigned char *)&f;
	unsigned char *q = (unsigned char *)&g;

	for (i=0; i<4; ++i,++p,++q){
		if (*p != *q){
			return i+1;
		}
	}
	return 0;
}

float to_float(unsigned long x)
{
	return *(float *)&x;
}

int main(void)
{
	float f,g;

	// Addition: exponent alignment (4, 8, 13, 16, 20, 24 bits)
	f = to_float(0x3f800000);
	g = to_float(0x3d800008);
	if (cmpfl(f+g, 0x3f880000)) return 10;
	g = to_float(0x3d800009);
	if (cmpfl(f+g, 0x3f880001)) return 11;
	g = to_float(0x3b800080);
	if (cmpfl(f+g, 0x3f808000)) return 12;
	g = to_float(0x3b800081);
	if (cmpfl(f+g, 0x3f808001)) return 13;
	g = to_float(0x39001000);
	if (cmpfl(f+g, 0x3f800400)) return 14;
	g = to_float(0x39001001);
	if (cmpfl(f+g, 0x3f800401)) return 15;
	g = to_float(0x37808000);
	if (cmpfl(f+g, 0x3f800080)) return 16;
	g = to_float(0x37808001);
	if (cmpfl(f+g, 0x3f800081)) return 17;
	g = to_float(0x35880000);
	if (cmpfl(f+g, 0x3f800008)) return 18;
	g = to_float(0x35880001);
	if (cmpfl(f+g, 0x3f800009)) return 19;
	g = to_float(0x33800000);
	if (cmpfl(f+g, 0x3f800000)) return 20;
	g = to_float(0x33800001);
	if (cmpfl(f+g, 0x3f800001)) return 21;

	// Addition: carry, below / at / above halfway
	f = to_float(0x3ff00000);
	g = to_float(0x3e000007);
	if (cmpfl(f+g, 0x40000000)) return 22;
	g = to_float(0x3e000008);
	if (cmpfl(f+g, 0x40000000)) return 23;
	g = to_float(0x3e000009);
	if (cmpfl(f+g, 0x40000001)) return 24;

	// TOS
	if (cmpfl(to_float(0x3f800000)+to_float(0x33800001), 0x3f800001)) return 25;

	// Subtraction: exponent alignment (4, 8, 13, 16, 20, 24 bits)
	f = to_float(0x3fc00000);
	g = to_float(0x3d800008);
	if (cmpfl(f-g, 0x3fb80000)) return 30;
	g = to_float(0x3d800009);
	if (cmpfl(f-g, 0x3fb7ffff)) return 31;
	g = to_float(0x3b800080);
	if (cmpfl(f-g, 0x3fbf8000)) return 32;
	g = to_float(0x3b800081);
	if (cmpfl(f-g, 0x3fbf7fff)) return 33;
	g = to_float(0x39001000);
	if (cmpfl(f-g, 0x3fbffc00)) return 34;
	g = to_float(0x39001001);
	if (cmpfl(f-g, 0x3fbffbff)) return 35;
	g = to_float(0x37808000);
	if (cmpfl(f-g, 0x3fbfff80)) return 36;
	g = to_float(0x37808001);
	if (cmpfl(f-g, 0x3fbfff7f)) return 37;
	g = to_float(0x35880000);
	if (cmpfl(f-g, 0x3fbffff8)) return 38;
	g = to_float(0x35880001);
	if (cmpfl(f-g, 0x3fbffff7)) return 39;
	g = to_float(0x33800000);
	if (cmpfl(f-g, 0x3fc00000)) return 40;
	g = to_float(0x33800001);
	if (cmpfl(f-g, 0x3fbfffff)) return 41;

	// Subtraction: normalization, below / at / above halfway
	f = to_float(0x3f800000);
	g = to_float(0x32ffffff);
	if (cmpfl(f-g, 0x3f800000)) return 42;
	g = to_float(0x33000000);
	if (cmpfl(f-g, 0x3f800000)) return 43;
	g = to_float(0x33000001);
	if (cmpfl(f-g, 0x3f7fffff)) return 44;

	// TOS
	if (cmpfl(to_float(0x3fc00000)-to_float(0x33800001), 0x3fbfffff)) return 45;

	// Multiplication: low 16 bits of 48-bit product
	f = to_float(0x3f800800);
	g = to_float(0x3f8007fe);
	if (cmpfl(f*g, 0x3f800ffe)) return 50;
	g = to_float(0x3f800800);
	if (cmpfl(f*g, 0x3f801000)) return 51;
	g = to_float(0x3f800802);
	if (cmpfl(f*g, 0x3f801003)) return 52;

	// Multiplication: low bit of guard byte
	f = to_float(0x3fc00100);
	g = to_float(0x3fc07f00);
	if (cmpfl(f*g, 0x40106000)) return 53;
	g = to_float(0x3fc08000);
	if (cmpfl(f*g, 0x401060c0)) return 54;
	g = to_float(0x3fc08100);
	if (cmpfl(f*g, 0x40106181)) return 55;

	// Multiplication: gradual underflow
	f = to_float(0x1a000000);
	g = to_float(0x1a000000);
	if (cmpfl(f*g, 0x00000000)) return 56;
	f = to_float(0x1a000001);
	g = to_float(0x1a000000);
	if (cmpfl(f*g, 0x00000001)) return 57;

	// TOS
	if (cmpfl(to_float(0x3fc00100)*to_float(0x3fc08100), 0x40106181)) return 58;

	// Division: gradual underflow
	f = to_float(0x0587f800);
	g = to_float(0x4e800000);
	if (cmpfl(f/g, 0x00000008)) return 70;
	f = to_float(0x05880000);
	g = to_float(0x4e800000);
	if (cmpfl(f/g, 0x00000008)) return 71;
	f = to_float(0x05880800);
	g = to_float(0x4e800000);
	if (cmpfl(f/g, 0x00000009)) return 72;

	// Division: halfway with zero / nonzero remainder
	f = to_float(0x00800001);
	g = to_float(0x40000000);
	if (cmpfl(f/g, 0x00400000)) return 73;
	f = to_float(0x00f00002);
	g = to_float(0x40700000);
	if (cmpfl(f/g, 0x00400001)) return 74;

	// TOS
	if (cmpfl(to_float(0x00f00002)/to_float(0x40700000), 0x00400001)) return 75;

	return 0;
}
