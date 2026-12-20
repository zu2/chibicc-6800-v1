int input;

int check(int first, _Bool flag, int last)
{
  if (first != 0x2345) return -1;
  if (last != 0x3456) return -2;
  return flag;
}

int (*indirect)(int, _Bool, int) = check;

int check_schar(int first, signed char flag, int last)
{
  if (first != 0x2345) return -1;
  if (last != 0x3456) return -2;
  return flag;
}

int (*indirect_schar)(int, signed char, int) = check_schar;

int check_uchar(int first, unsigned char flag, int last)
{
  if (first != 0x2345) return -1;
  if (last != 0x3456) return -2;
  return flag;
}

int (*indirect_uchar)(int, unsigned char, int) = check_uchar;

signed char delta;
unsigned char count;
int result;
int calls;

unsigned int next(void)
{
  calls++;
  return 1;
}

int check_int(int first, int value, int last)
{
  if (first != 0x2345 || last != 0x3456) return 3000;
  return value;
}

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

  if (check(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 90;
  if (indirect(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 91;
  if (check_schar(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 92;
  if (indirect_schar(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 93;
  if (check_uchar(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 94;
  if (indirect_uchar(0x2345, ((0 && input) ? 1 : 0) && input, 0x3456) != 0) return 95;

  if (check(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 100;
  if (indirect(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 101;
  if (check_schar(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 102;
  if (indirect_schar(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 103;
  if (check_uchar(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 104;
  if (indirect_uchar(0x2345, ((1 || input) ? 1 : 0) || input, 0x3456) != 1) return 105;

  if (check(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 110;
  if (indirect(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 111;
  if (check_schar(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 112;
  if (indirect_schar(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 113;
  if (check_uchar(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 114;
  if (indirect_uchar(0x2345, ((1 || input) ? 1 : 0) && input, 0x3456) != 1) return 115;

  if (check(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 120;
  if (indirect(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 121;
  if (check_schar(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 122;
  if (indirect_schar(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 123;
  if (check_uchar(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 124;
  if (indirect_uchar(0x2345, ((0 && input) ? 1 : 0) || input, 0x3456) != 1) return 125;

  if (check(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 130;
  if (indirect(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 131;
  if (check_schar(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 132;
  if (indirect_schar(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 133;
  if (check_uchar(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 134;
  if (indirect_uchar(0x2345, ((1 || input) ? 1 : 0) && (((0 && input) ? 1 : 0) && input), 0x3456) != 0) return 135;

  if (check(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 140;
  if (indirect(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 141;
  if (check_schar(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 142;
  if (indirect_schar(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 143;
  if (check_uchar(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 144;
  if (indirect_uchar(0x2345, ((0 && input) ? 1 : 0) || (((1 || input) ? 1 : 0) || input), 0x3456) != 1) return 145;

  delta = -2;
  count = 200;
  result = (unsigned char)(delta + (input != 0));
  if (result != 255) return 150;
  result = (signed char)(count + (input != 0));
  if (result != -55) return 151;

  if (check_int(0x2345, (unsigned char)(delta + (input != 0)), 0x3456) != 255) return 152;
  if (check_int(0x2345, (unsigned char)((input != 0) + delta), 0x3456) != 255) return 153;
  if (check_int(0x2345, (unsigned char)(delta - (input != 0)), 0x3456) != 253) return 154;

  if (check_int(0x2345, (unsigned char)(delta + !input), 0x3456) != 254) return 155;
  if (check_int(0x2345, (unsigned char)(!input + delta), 0x3456) != 254) return 156;
  if (check_int(0x2345, (unsigned char)(delta - !input), 0x3456) != 254) return 157;

  if (check_int(0x2345, (unsigned char)(delta + !!input), 0x3456) != 255) return 158;
  if (check_int(0x2345, (unsigned char)(!!input + delta), 0x3456) != 255) return 159;
  if (check_int(0x2345, (unsigned char)(delta - !!input), 0x3456) != 253) return 160;

  if (check_int(0x2345, (unsigned char)(delta + (input == 0)), 0x3456) != 254) return 161;
  if (check_int(0x2345, (unsigned char)((input == 0) + delta), 0x3456) != 254) return 162;
  if (check_int(0x2345, (unsigned char)(delta - (input == 0)), 0x3456) != 254) return 163;

  if (check_int(0x2345, (signed char)(count + (input != 0)), 0x3456) != -55) return 164;
  if (check_int(0x2345, (signed char)((input != 0) + count), 0x3456) != -55) return 165;
  if (check_int(0x2345, (signed char)(count - (input != 0)), 0x3456) != -57) return 166;

  if (check_int(0x2345, (signed char)(count + !input), 0x3456) != -56) return 167;
  if (check_int(0x2345, (signed char)(!input + count), 0x3456) != -56) return 168;
  if (check_int(0x2345, (signed char)(count - !input), 0x3456) != -56) return 169;

  if (check_int(0x2345, (signed char)(count + !!input), 0x3456) != -55) return 170;
  if (check_int(0x2345, (signed char)(!!input + count), 0x3456) != -55) return 171;
  if (check_int(0x2345, (signed char)(count - !!input), 0x3456) != -57) return 172;

  if (check_int(0x2345, (signed char)(count + (input == 0)), 0x3456) != -56) return 173;
  if (check_int(0x2345, (signed char)((input == 0) + count), 0x3456) != -56) return 174;
  if (check_int(0x2345, (signed char)(count - (input == 0)), 0x3456) != -56) return 175;

  delta = 2;
  if (check_int(0x2345, (unsigned char)((input != 0) - delta), 0x3456) != 255) return 176;
  if (check_int(0x2345, (unsigned char)(!input - delta), 0x3456) != 254) return 177;
  if (check_int(0x2345, (unsigned char)(!!input - delta), 0x3456) != 255) return 178;
  if (check_int(0x2345, (unsigned char)((input == 0) - delta), 0x3456) != 254) return 179;

  result = (signed char)(count << 0);
  if (result != -56) return 180;
  result = (signed char)(count << ((0 && input) ? 1 : 0));
  if (result != -56) return 181;

  delta = -2;
  result = (delta >> 8) & 255;
  if (result != 255) return 190;
  result = (delta >> 9) & 255;
  if (result != 255) return 191;
  result = (delta >> 10) & 255;
  if (result != 255) return 192;
  result = (delta >> 11) & 255;
  if (result != 255) return 193;
  result = (delta >> 12) & 255;
  if (result != 255) return 194;
  result = (delta >> 13) & 255;
  if (result != 255) return 195;
  result = (delta >> 14) & 255;
  if (result != 255) return 196;
  result = (delta >> 15) & 255;
  if (result != 255) return 197;
  result = (delta >> ((0 && input) ? 0 : 8)) & 255;
  if (result != 255) return 198;

  calls = 0;
  result = (unsigned char)(next() << 8);
  if (calls != 1 || result != 0) return 200;
  calls = 0;
  result = (unsigned char)(next() << 9);
  if (calls != 1 || result != 0) return 201;
  calls = 0;
  result = (unsigned char)(next() << 10);
  if (calls != 1 || result != 0) return 202;
  calls = 0;
  result = (unsigned char)(next() << 11);
  if (calls != 1 || result != 0) return 203;
  calls = 0;
  result = (unsigned char)(next() << 12);
  if (calls != 1 || result != 0) return 204;
  calls = 0;
  result = (unsigned char)(next() << 13);
  if (calls != 1 || result != 0) return 205;
  calls = 0;
  result = (unsigned char)(next() << 14);
  if (calls != 1 || result != 0) return 206;
  calls = 0;
  result = (unsigned char)(next() << 15);
  if (calls != 1 || result != 0) return 207;

  return 0;
}
