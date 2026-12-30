unsigned long u;
long s;

int main(void)
{
  u = 0x92345678UL;
  if ((u << 7) != 0x1a2b3c00UL) return 1;
  if ((u << 8) != 0x34567800UL) return 2;
  if ((u << 9) != 0x68acf000UL) return 3;
  if ((u << 15) != 0x2b3c0000UL) return 4;
  if ((u << 16) != 0x56780000UL) return 5;
  if ((u << 17) != 0xacf00000UL) return 6;
  if ((u << 23) != 0x3c000000UL) return 7;
  if ((u << 24) != 0x78000000UL) return 8;
  if ((u << 25) != 0xf0000000UL) return 9;
  if ((u >> 7) != 0x012468acUL) return 10;
  if ((u >> 8) != 0x00923456UL) return 11;
  if ((u >> 9) != 0x00491a2bUL) return 12;
  if ((u >> 15) != 0x00012468UL) return 13;
  if ((u >> 16) != 0x00009234UL) return 14;
  if ((u >> 17) != 0x0000491aUL) return 15;
  if ((u >> 23) != 0x00000124UL) return 16;
  if ((u >> 24) != 0x00000092UL) return 17;
  if ((u >> 25) != 0x00000049UL) return 18;

  s = (long)0x92345678UL;
  if ((unsigned long)(s >> 7) != 0xff2468acUL) return 19;
  if ((unsigned long)(s >> 8) != 0xff923456UL) return 20;
  if ((unsigned long)(s >> 9) != 0xffc91a2bUL) return 21;
  if ((unsigned long)(s >> 15) != 0xffff2468UL) return 22;
  if ((unsigned long)(s >> 16) != 0xffff9234UL) return 23;
  if ((unsigned long)(s >> 17) != 0xffffc91aUL) return 24;
  if ((unsigned long)(s >> 23) != 0xffffff24UL) return 25;
  if ((unsigned long)(s >> 24) != 0xffffff92UL) return 26;
  if ((unsigned long)(s >> 25) != 0xffffffc9UL) return 27;

  s = (long)0x12345678UL;
  if ((unsigned long)(s >> 7) != 0x002468acUL) return 28;
  if ((unsigned long)(s >> 8) != 0x00123456UL) return 29;
  if ((unsigned long)(s >> 9) != 0x00091a2bUL) return 30;
  if ((unsigned long)(s >> 15) != 0x00002468UL) return 31;
  if ((unsigned long)(s >> 16) != 0x00001234UL) return 32;
  if ((unsigned long)(s >> 17) != 0x0000091aUL) return 33;
  if ((unsigned long)(s >> 23) != 0x00000024UL) return 34;
  if ((unsigned long)(s >> 24) != 0x00000012UL) return 35;
  if ((unsigned long)(s >> 25) != 0x00000009UL) return 36;

  if (((u >> 16) << 16) != 0x92340000UL) return 37;
  if (((u << 16) >> 16) != 0x00005678UL) return 38;
  if ((((u >> 16) << 16) >> 16) != 0x00009234UL) return 39;

  return 0;
}
