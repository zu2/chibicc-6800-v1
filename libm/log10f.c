#include <math.h>

#define LOG2_10  0x1.a934f0p+1f

float log10f(float x)
{
  return log2f(x) / LOG2_10;
}
