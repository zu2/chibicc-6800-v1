int select_then, input;
unsigned char flag;
_Bool bit;

int check(int first, unsigned char value, int last)
{
  if (first != 0x2345 || last != 0x3456)
    return -1;
  return value;
}

int (*indirect)(int, unsigned char, int) = check;

unsigned char nested(int outer, int inner)
{
  return outer ? (unsigned char)(inner ? (_Bool)input : 0) : 0;
}

int main(void)
{
  select_then = 1;
  input = 2;
  if (select_then && (flag = select_then ? (_Bool)input : 0)) {
    if (flag != 1) return 1;
  } else {
    return 2;
  }

  select_then = 0;
  input = 256;
  if (!select_then && (flag = select_then ? 0 : (_Bool)input)) {
    if (flag != 1) return 3;
  } else {
    return 4;
  }

  if (nested(1, 1) != 1) return 5;
  if (nested(1, 0) != 0) return 6;
  if (nested(0, 1) != 0) return 7;
  if (check(0x2345, select_then ? 0 : (_Bool)input, 0x3456) != 1) return 8;
  if (indirect(0x2345, select_then ? 0 : (_Bool)input, 0x3456) != 1) return 9;

  input = 0;
  if (nested(1, 1) != 0) return 10;
  if (!_Generic((unsigned char)bit, unsigned char: 1, default: 0)) return 11;
  if (!_Generic((unsigned char)(_Bool)input, unsigned char: 1, default: 0)) return 12;
  return 0;
}
