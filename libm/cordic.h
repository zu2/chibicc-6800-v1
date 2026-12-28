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

// 2^-12 <= |x| < 0.75
float __cordic_tanh_core(float x);
// exp(2*a) = q * 2^(n-30)
float __cordic_tanh_exp(unsigned long q, int n);

#endif
