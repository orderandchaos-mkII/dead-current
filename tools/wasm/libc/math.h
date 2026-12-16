#pragma once
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_NORMAL 4
#define FP_SUBNORMAL 3
#define FP_ZERO 2
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define HUGE_VALL __builtin_huge_vall()
typedef float float_t;
typedef double double_t;
extern "C" {
#define DC_MATH(f) double f(double); float f##f(float); long double f##l(long double);
#define DC_MATH2(f) double f(double,double); float f##f(float,float); long double f##l(long double,long double);
DC_MATH(sin) DC_MATH(cos) DC_MATH(tan) DC_MATH(asin) DC_MATH(acos) DC_MATH(atan)
DC_MATH(sinh) DC_MATH(cosh) DC_MATH(tanh) DC_MATH(asinh) DC_MATH(acosh) DC_MATH(atanh)
DC_MATH(sqrt) DC_MATH(cbrt) DC_MATH(fabs) DC_MATH(ceil) DC_MATH(floor) DC_MATH(round)
DC_MATH(exp) DC_MATH(exp2) DC_MATH(expm1) DC_MATH(log) DC_MATH(log10) DC_MATH(log2)
DC_MATH(log1p) DC_MATH(rint) DC_MATH(nearbyint) DC_MATH(trunc) DC_MATH(erf) DC_MATH(erfc)
DC_MATH(tgamma) DC_MATH(lgamma) DC_MATH(logb)
DC_MATH2(pow) DC_MATH2(fmod) DC_MATH2(atan2) DC_MATH2(hypot) DC_MATH2(remainder)
DC_MATH2(fmin) DC_MATH2(fmax) DC_MATH2(fdim) DC_MATH2(copysign) DC_MATH2(nextafter)
#undef DC_MATH
#undef DC_MATH2
long lround(double); long lroundf(float); long lroundl(long double);
long long llround(double); long long llroundf(float); long long llroundl(long double);
double ldexp(double,int);float ldexpf(float,int);long double ldexpl(long double,int);
double frexp(double,int*);float frexpf(float,int*);long double frexpl(long double,int*);
}
