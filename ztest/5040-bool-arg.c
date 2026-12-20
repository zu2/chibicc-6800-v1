int input;

int check(int first, _Bool flag, int last)
{
  if (first != 0x2345) return -1;
  if (last != 0x3456) return -2;
  return flag;
}

int (*indirect)(int, _Bool, int) = check;

int main(void)
{
  input = 0x1234;
  if (check(0x2345, input < 10, 0x3456) != 0) return 10;
  if (indirect(0x2345, input < 10, 0x3456) != 0) return 11;

  if (check(0x2345, input >= 10, 0x3456) != 1) return 20;
  if (indirect(0x2345, input >= 10, 0x3456) != 1) return 21;

  if (check(0x2345, !input, 0x3456) != 0) return 30;
  if (indirect(0x2345, !input, 0x3456) != 0) return 31;

  if (check(0x2345, !!input, 0x3456) != 1) return 40;
  if (indirect(0x2345, !!input, 0x3456) != 1) return 41;

  if (check(0x2345, input && input, 0x3456) != 1) return 50;
  if (indirect(0x2345, input && input, 0x3456) != 1) return 51;

  if (check(0x2345, input || input, 0x3456) != 1) return 60;
  if (indirect(0x2345, input || input, 0x3456) != 1) return 61;

  if (check(0x2345, !(0 && input), 0x3456) != 1) return 70;
  if (indirect(0x2345, !(0 && input), 0x3456) != 1) return 71;

  if (check(0x2345, !(float)(1 || input), 0x3456) != 0) return 80;
  if (indirect(0x2345, !(float)(1 || input), 0x3456) != 0) return 81;

  return 0;
}
