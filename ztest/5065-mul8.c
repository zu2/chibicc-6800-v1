unsigned char a, b;
signed char s, t;
unsigned int w;

int main(void)
{
  a = 255;
  b = 255;
  if ((unsigned int)a * b != 65025u) return 1;
  if (a * (unsigned int)b != 65025u) return 2;
  if ((unsigned int)a * (unsigned int)b != 65025u) return 3;
  if ((unsigned short)a * b != 65025u) return 4;
  if (a * 201u != 51255u) return 5;
  if ((unsigned int)a * 201 != 51255u) return 6;
  if ((unsigned char)((unsigned int)a * b) != 1) return 7;

  b = 127;
  if (a * b != 32385) return 8;
  b = 0;
  if ((unsigned int)a * b != 0) return 9;

  s = -128;
  t = 127;
  b = 255;
  if (s * t != -16256) return 10;
  if (t * s != -16256) return 11;
  if ((unsigned int)s * t != 49280u) return 12;
  if (s * b != -32640) return 13;
  if ((unsigned int)s * b != 32896u) return 14;
  if ((unsigned int)a * s != 32896u) return 15;
  if ((unsigned char)((unsigned int)s * b) != 128) return 16;
  if ((unsigned char)((unsigned int)a * s) != 128) return 17;

  t = -128;
  if (s * t != 16384) return 18;

  w = 256;
  if ((unsigned int)a * w != 65280u) return 19;
  if (w * (unsigned int)a != 65280u) return 20;

  return 0;
}
