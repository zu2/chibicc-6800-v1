signed char high, low, base;
int active;

int main(void)
{
  active = 1;
  high = 127;
  low = -128;
  base = -2;

  if (active && (signed char)(high + 1) > 0) return 1;
  if (active && (signed char)(low - 1) < 0) return 2;
  if (!(active && (signed char)(high + 1) <= 0)) return 3;
  if (!(active && (signed char)(low - 1) >= 0)) return 4;

  if (active && (signed char)(base + 2) < (signed char)(high + 1)) return 5;
  if (active && (signed char)(base + 2) > (signed char)(low - 1)) return 6;
  if (!(active && (signed char)(base + 2) >= (signed char)(high + 1))) return 7;
  if (!(active && (signed char)(base + 2) <= (signed char)(low - 1))) return 8;
  return 0;
}
