#ifndef CORDIC_H
#define CORDIC_H

// r: reduced angle in radians
float __cordic_sin(float r);
float __cordic_cos(float r);
float __cordic_tan_core(float r);
float __cordic_cot_core(float r);    // -cot(r)

// 0 < a < 1, d = m - 1
float __cordic_atan_core(float a);
float __cordic_asin_fixed(float a);
float __cordic_half_fixed(float a);
float __cordic_log_core(float d);
float __cordic_log2_core(float d);

// z and exp(z): Q30
unsigned long __cordic_exp_q30(long z);

#endif
