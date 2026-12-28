#ifndef CORDIC_H
#define CORDIC_H

// Unreduced argument (|x| >= 1)
float __cordic_rsin(float x);
float __cordic_rcos(float x);
float __cordic_rtan(float x);
// r: angle in radians (|r| < 1)
float __cordic_sin(float r);
float __cordic_cos(float r);
float __cordic_tan_core(float r);

// 0 < a < 1, d = m - 1
float __cordic_atan_core(float a);
// normal x, y, |exp(x) - exp(y)| <= 13
float __cordic_atan2_core(float y, float x);
float __cordic_asin_fixed(float a);
float __cordic_half_fixed(float a);
float __cordic_log_core(float d);
float __cordic_log2_core(float d);
float __cordic_log10_core(float d);

// z and exp(z): Q30
unsigned long __cordic_exp_q30(long z);
unsigned long __cordic_exp2_q30(long z);
// z: Q31, exp10(z): Q30
unsigned long __cordic_exp10_q31(long z);

// |x| < 0.5
float __cordic_expm1_core(float x);
// |x| < 0.75
float __cordic_sinh_core(float x);
float __cordic_cosh_core(float x);
float __cordic_tanh_core(float x);
// a = z * 2^-30 + n * ln(2)
float __cordic_sinh_reduced(long z, int n);
float __cordic_cosh_reduced(long z, int n);
// -2*a = z * 2^-30 + n * ln(2)
float __cordic_tanh_q30(long z, int n);

#endif
