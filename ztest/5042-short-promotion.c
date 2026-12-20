short s;
unsigned short u;
int i;
unsigned int ui;

int main(void)
{
  if (!_Generic(s + i, int: 1, default: 0)) return 1;
  if (!_Generic(i + s, int: 1, default: 0)) return 2;
  if (!_Generic(s + s, int: 1, default: 0)) return 3;
  if (!_Generic(s * 2, int: 1, default: 0)) return 4;
  if (!_Generic(u + i, unsigned int: 1, default: 0)) return 5;
  if (!_Generic(i + u, unsigned int: 1, default: 0)) return 6;
  if (!_Generic(u + u, unsigned int: 1, default: 0)) return 7;
  if (!_Generic(s + u, unsigned int: 1, default: 0)) return 8;
  if (!_Generic(u + s, unsigned int: 1, default: 0)) return 9;
  if (!_Generic(-s, int: 1, default: 0)) return 10;
  if (!_Generic(~u, unsigned int: 1, default: 0)) return 11;
  if (!_Generic(s << 1, int: 1, default: 0)) return 12;
  if (!_Generic(u >> 1, unsigned int: 1, default: 0)) return 13;
  if (!_Generic((int)s, int: 1, default: 0)) return 14;
  if (!_Generic((short)i, short: 1, default: 0)) return 15;
  if (!_Generic((unsigned int)u, unsigned int: 1, default: 0)) return 16;
  if (!_Generic((unsigned short)ui, unsigned short: 1, default: 0)) return 17;
  return 0;
}
