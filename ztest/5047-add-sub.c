int *ptr;
char *bytes;
unsigned char count;
int input;
char array[32];

int main(void)
{
  ptr = (int *)0x1004;
  bytes = (char *)ptr;
  if ((ptr + 1) - (int *)0x1000 != 3) return 1;
  if ((ptr - 1) - (int *)0x1000 != 1) return 2;
  if ((int *)(bytes + 2) - (int *)0x1000 != 3) return 3;

  count = 254;
  if ((unsigned)((char *)(unsigned char)(count + 1) + 1) != 256) return 4;
  count = 255;
  if ((unsigned)((char *)(unsigned char)(count + 1) - 1) != 65535U) return 5;

  input = 32767;
  if (input + (-32767 - 1) - 32767 > 0) return 6;
  input = -32768;
  if (input - (-32767 - 1) - (-32767) < 0) return 7;

  input = 12;
  if (input + 3 + 5 != 20) return 8;
  if (input + 3 - 5 != 10) return 9;
  if (input - 3 + 5 != 14) return 10;
  if (input - 3 - 5 != 4) return 11;
  if ((char *)(array + input) + 5 != array + 17) return 12;
  if ((char *)(array + input) - 5 != array + 7) return 13;
  return 0;
}
