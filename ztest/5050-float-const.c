int eq = 1.0f == 1.5f;
int ne = 1.0f != 1.5f;
int lt = 1.0f < 1.5f;
int le = 1.5f <= 1.0f;
int gt = 1.5f > 1.0f;
int ge = 1.0f >= 1.5f;

int value;
float selected = &value ? 1.0f : 2.0f;

int main(void)
{
  if (eq != 0) return 1;
  if (ne != 1) return 2;
  if (lt != 1) return 3;
  if (le != 0) return 4;
  if (gt != 1) return 5;
  if (ge != 0) return 6;

  if (1.0f == 1.5f) return 7;
  if (!(1.0f != 1.5f)) return 8;
  if (!(1.0f < 1.5f)) return 9;
  if (1.5f <= 1.0f) return 10;
  if (!(1.5f > 1.0f)) return 11;
  if (1.0f >= 1.5f) return 12;

  if (!(-0.5f < 0.0f)) return 13;
  if (!(1 < 1.5f)) return 14;
  if (!(1.5f > 1)) return 15;
  if (0.25f + 0.25f == 0.0f) return 16;

  value = 7;
  if ((0.5f ? value : 0) != 7) return 17;
  if ((-0.5f ? value : 0) != 7) return 18;
  if (selected != 1.0f) return 19;
  return 0;
}
