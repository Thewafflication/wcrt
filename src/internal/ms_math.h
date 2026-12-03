/** @file ms_math.h @brief Internal adapters for Microsoft math exceptions. */
#ifndef WCRT_INTERNAL_MS_MATH_H
#define WCRT_INTERNAL_MS_MATH_H

double __wcrt_ms_x86_math_exception(
    char *name, int type, double argument, double result);

#endif
