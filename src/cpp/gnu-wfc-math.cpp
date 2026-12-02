/** @file gnu-wfc-math.cpp @brief Selects WCRT's C++ exponential and power ranges. */

#include <math.h>

extern "C" double __wrap_exp(double value)
{
    return __wcrt_exp_cpp(value);
}

extern "C" double __wrap_pow(double base, double exponent)
{
    return __wcrt_pow_cpp(base, exponent);
}
