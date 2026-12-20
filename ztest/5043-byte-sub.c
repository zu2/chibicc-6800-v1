unsigned char count;
signed char delta;
int active, input, calls;

int read_input(void)
{
  calls++;
  return input;
}

int main(void)
{
  active = 1;
  count = 255;
  delta = -1;
  input = 511;
  if (active && (unsigned char)(count - delta)) return 1;
  if (active && (signed char)(delta - count)) return 2;
  if (active && (unsigned char)(delta - input)) return 3;
  if (active && (signed char)(input - count)) return 4;
  if (active && (unsigned char)(count - (-1))) return 5;
  if (active && (signed char)(255 - delta)) return 6;

  count = 0;
  if (active && (unsigned char)(count - 256)) return 7;
  if (active && (unsigned char)(256 - count)) return 8;
  if (active && (signed char)(delta - 255)) return 9;
  if (!active || (unsigned char)(count - 257)) {
    if ((unsigned char)(count - 257) != 255) return 10;
  } else {
    return 11;
  }

  count = 128;
  delta = -128;
  if (active && (unsigned char)(count - delta)) return 12;
  if (active && (signed char)(delta - 128)) return 13;
  if ((unsigned char)(count + delta) != 0) return 14;
  if ((unsigned char)(delta * 255) != 128) return 15;

  input = 0;
  if ((unsigned char)(delta - (input == 0)) != 127) return 16;
  if ((unsigned char)((input == 0) - count) != 129) return 17;
  if ((unsigned char)((input != 0) - (delta < 0)) != 255) return 18;
  if ((unsigned char)((input == 0) + (delta < 0)) != 2) return 19;

  count = 1;
  calls = 0;
  if (active && (unsigned char)(count - !read_input())) return 20;
  if (calls != 1) return 21;
  active = 0;
  if (active && (unsigned char)(count - !read_input())) return 22;
  if (calls != 1) return 23;
  return 0;
}
