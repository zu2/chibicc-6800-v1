#include <stdarg.h>

int input, result;

int identity(int value)
{
  return value;
}

int middle(int first, int value, int last)
{
  if (first != 0x2345 || last != 0x3456) return -1;
  return value;
}

int (*indirect)(int, int, int) = middle;

int variadic(int first, ...)
{
  va_list args;
  va_start(args, first);
  int value = va_arg(args, int);
  int last = va_arg(args, int);
  va_end(args);
  return middle(first, value, last);
}

int (*indirect_va)(int, ...) = variadic;

int return_one(void)
{
  if (input < 10) {
    return 42;
  }
  return !(0 && input);
}

int return_zero(void)
{
  if (input < 10) {
    return 42;
  }
  return !(float)(1 || input);
}

int main(void)
{
  input = 0x1234;
  if (return_one() != 1) return 1;
  if (return_zero() != 0) return 2;

  result = input < 10 ? 42 : !(0 && input);
  if (result != 1) return 10;
  result = (input + 1, !(0 && input));
  if (result != 1) return 11;
  result = (input < 10 ? 42 : !(0 && input)) + 2;
  if (result != 3) return 12;
  if (identity(input < 10 ? 42 : !(0 && input)) != 1) return 13;
  if (middle(0x2345, !(0 && input), 0x3456) != 1) return 14;
  if (indirect(0x2345, !(0 && input), 0x3456) != 1) return 15;
  if (variadic(0x2345, !(0 && input), 0x3456) != 1) return 16;
  if (indirect_va(0x2345, !(0 && input), 0x3456) != 1) return 17;

  result = input < 10 ? 42 : !(1 || input);
  if (result != 0) return 20;
  result = (input + 1, !(1 || input));
  if (result != 0) return 21;
  result = (input < 10 ? 42 : !(1 || input)) + 2;
  if (result != 2) return 22;
  if (identity(input < 10 ? 42 : !(1 || input)) != 0) return 23;
  if (middle(0x2345, !(1 || input), 0x3456) != 0) return 24;
  if (indirect(0x2345, !(1 || input), 0x3456) != 0) return 25;
  if (variadic(0x2345, !(1 || input), 0x3456) != 0) return 26;
  if (indirect_va(0x2345, !(1 || input), 0x3456) != 0) return 27;

  result = input < 10 ? 42 : !(float)(0 && input);
  if (result != 1) return 30;
  result = (input + 1, !(float)(0 && input));
  if (result != 1) return 31;
  result = (input < 10 ? 42 : !(float)(0 && input)) + 2;
  if (result != 3) return 32;
  if (identity(input < 10 ? 42 : !(float)(0 && input)) != 1) return 33;
  if (middle(0x2345, !(float)(0 && input), 0x3456) != 1) return 34;
  if (indirect(0x2345, !(float)(0 && input), 0x3456) != 1) return 35;
  if (variadic(0x2345, !(float)(0 && input), 0x3456) != 1) return 36;
  if (indirect_va(0x2345, !(float)(0 && input), 0x3456) != 1) return 37;

  result = input < 10 ? 42 : !(float)(1 || input);
  if (result != 0) return 40;
  result = (input + 1, !(float)(1 || input));
  if (result != 0) return 41;
  result = (input < 10 ? 42 : !(float)(1 || input)) + 2;
  if (result != 2) return 42;
  if (identity(input < 10 ? 42 : !(float)(1 || input)) != 0) return 43;
  if (middle(0x2345, !(float)(1 || input), 0x3456) != 0) return 44;
  if (indirect(0x2345, !(float)(1 || input), 0x3456) != 0) return 45;
  if (variadic(0x2345, !(float)(1 || input), 0x3456) != 0) return 46;
  if (indirect_va(0x2345, !(float)(1 || input), 0x3456) != 0) return 47;

  result = input < 10 ? 42 : 0 && input;
  if (result != 0) return 50;
  result = (input + 1, 0 && input);
  if (result != 0) return 51;
  result = (input < 10 ? 42 : 0 && input) + 2;
  if (result != 2) return 52;
  if (identity(input < 10 ? 42 : 0 && input) != 0) return 53;
  if (middle(0x2345, 0 && input, 0x3456) != 0) return 54;
  if (indirect(0x2345, 0 && input, 0x3456) != 0) return 55;
  if (variadic(0x2345, 0 && input, 0x3456) != 0) return 56;
  if (indirect_va(0x2345, 0 && input, 0x3456) != 0) return 57;

  result = input < 10 ? 42 : 1 || input;
  if (result != 1) return 60;
  result = (input + 1, 1 || input);
  if (result != 1) return 61;
  result = (input < 10 ? 42 : 1 || input) + 2;
  if (result != 3) return 62;
  if (identity(input < 10 ? 42 : 1 || input) != 1) return 63;
  if (middle(0x2345, 1 || input, 0x3456) != 1) return 64;
  if (indirect(0x2345, 1 || input, 0x3456) != 1) return 65;
  if (variadic(0x2345, 1 || input, 0x3456) != 1) return 66;
  if (indirect_va(0x2345, 1 || input, 0x3456) != 1) return 67;

  result = input < 10 ? 42 : 1 && input;
  if (result != 1) return 70;
  result = (input + 1, 1 && input);
  if (result != 1) return 71;
  result = (input < 10 ? 42 : 1 && input) + 2;
  if (result != 3) return 72;
  if (identity(input < 10 ? 42 : 1 && input) != 1) return 73;
  if (middle(0x2345, 1 && input, 0x3456) != 1) return 74;
  if (indirect(0x2345, 1 && input, 0x3456) != 1) return 75;
  if (variadic(0x2345, 1 && input, 0x3456) != 1) return 76;
  if (indirect_va(0x2345, 1 && input, 0x3456) != 1) return 77;

  result = input < 10 ? 42 : 0 || input;
  if (result != 1) return 80;
  result = (input + 1, 0 || input);
  if (result != 1) return 81;
  result = (input < 10 ? 42 : 0 || input) + 2;
  if (result != 3) return 82;
  if (identity(input < 10 ? 42 : 0 || input) != 1) return 83;
  if (middle(0x2345, 0 || input, 0x3456) != 1) return 84;
  if (indirect(0x2345, 0 || input, 0x3456) != 1) return 85;
  if (variadic(0x2345, 0 || input, 0x3456) != 1) return 86;
  if (indirect_va(0x2345, 0 || input, 0x3456) != 1) return 87;

  result = input < 10 ? 42 : !!input;
  if (result != 1) return 90;
  result = (input + 1, !!input);
  if (result != 1) return 91;
  result = (input < 10 ? 42 : !!input) + 2;
  if (result != 3) return 92;
  if (identity(input < 10 ? 42 : !!input) != 1) return 93;
  if (middle(0x2345, !!input, 0x3456) != 1) return 94;
  if (indirect(0x2345, !!input, 0x3456) != 1) return 95;
  if (variadic(0x2345, !!input, 0x3456) != 1) return 96;
  if (indirect_va(0x2345, !!input, 0x3456) != 1) return 97;

  result = input < 10 ? 42 : input == 0;
  if (result != 0) return 100;
  result = (input + 1, input == 0);
  if (result != 0) return 101;
  result = (input < 10 ? 42 : input == 0) + 2;
  if (result != 2) return 102;
  if (identity(input < 10 ? 42 : input == 0) != 0) return 103;
  if (middle(0x2345, input == 0, 0x3456) != 0) return 104;
  if (indirect(0x2345, input == 0, 0x3456) != 0) return 105;
  if (variadic(0x2345, input == 0, 0x3456) != 0) return 106;
  if (indirect_va(0x2345, input == 0, 0x3456) != 0) return 107;

  result = input < 10 ? 42 : input != 0;
  if (result != 1) return 110;
  result = (input + 1, input != 0);
  if (result != 1) return 111;
  result = (input < 10 ? 42 : input != 0) + 2;
  if (result != 3) return 112;
  if (identity(input < 10 ? 42 : input != 0) != 1) return 113;
  if (middle(0x2345, input != 0, 0x3456) != 1) return 114;
  if (indirect(0x2345, input != 0, 0x3456) != 1) return 115;
  if (variadic(0x2345, input != 0, 0x3456) != 1) return 116;
  if (indirect_va(0x2345, input != 0, 0x3456) != 1) return 117;

  result = input < 10 ? 42 : input < 10;
  if (result != 0) return 120;
  result = (input + 1, input < 10);
  if (result != 0) return 121;
  result = (input < 10 ? 42 : input < 10) + 2;
  if (result != 2) return 122;
  if (identity(input < 10 ? 42 : input < 10) != 0) return 123;
  if (middle(0x2345, input < 10, 0x3456) != 0) return 124;
  if (indirect(0x2345, input < 10, 0x3456) != 0) return 125;
  if (variadic(0x2345, input < 10, 0x3456) != 0) return 126;
  if (indirect_va(0x2345, input < 10, 0x3456) != 0) return 127;

  result = input < 10 ? 42 : input >= 10;
  if (result != 1) return 130;
  result = (input + 1, input >= 10);
  if (result != 1) return 131;
  result = (input < 10 ? 42 : input >= 10) + 2;
  if (result != 3) return 132;
  if (identity(input < 10 ? 42 : input >= 10) != 1) return 133;
  if (middle(0x2345, input >= 10, 0x3456) != 1) return 134;
  if (indirect(0x2345, input >= 10, 0x3456) != 1) return 135;
  if (variadic(0x2345, input >= 10, 0x3456) != 1) return 136;
  if (indirect_va(0x2345, input >= 10, 0x3456) != 1) return 137;

  result = input < 10 ? 42 : input > 10;
  if (result != 1) return 140;
  result = (input + 1, input > 10);
  if (result != 1) return 141;
  result = (input < 10 ? 42 : input > 10) + 2;
  if (result != 3) return 142;
  if (identity(input < 10 ? 42 : input > 10) != 1) return 143;
  if (middle(0x2345, input > 10, 0x3456) != 1) return 144;
  if (indirect(0x2345, input > 10, 0x3456) != 1) return 145;
  if (variadic(0x2345, input > 10, 0x3456) != 1) return 146;
  if (indirect_va(0x2345, input > 10, 0x3456) != 1) return 147;

  result = input < 10 ? 42 : input <= 10;
  if (result != 0) return 150;
  result = (input + 1, input <= 10);
  if (result != 0) return 151;
  result = (input < 10 ? 42 : input <= 10) + 2;
  if (result != 2) return 152;
  if (identity(input < 10 ? 42 : input <= 10) != 0) return 153;
  if (middle(0x2345, input <= 10, 0x3456) != 0) return 154;
  if (indirect(0x2345, input <= 10, 0x3456) != 0) return 155;
  if (variadic(0x2345, input <= 10, 0x3456) != 0) return 156;
  if (indirect_va(0x2345, input <= 10, 0x3456) != 0) return 157;

  return 0;
}
