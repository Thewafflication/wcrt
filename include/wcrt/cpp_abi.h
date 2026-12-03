/**
 * @file cpp_abi.h
 * @brief Checks scalar ABI prerequisites for extended C++ consumer headers.
 */

#ifndef WCRT_CPP_ABI_H
#define WCRT_CPP_ABI_H

#if defined(__cplusplus) && __cplusplus >= 201103L
static_assert(sizeof(wchar_t) == 2,
    "WCRT C++ consumers require a 16-bit Windows wchar_t");
static_assert(sizeof(double) == 8 && sizeof(long double) == 8,
    "WCRT requires binary64 long double; GCC consumers must use "
    "-mlong-double-64");
#if defined(__GNUC__) && defined(__LDBL_MANT_DIG__)
static_assert(__LDBL_MANT_DIG__ == 53,
    "WCRT requires 53-bit long double precision; use -mlong-double-64");
#endif
#endif

#endif
