/** @file narrow-headers.cpp @brief C++11/20 C99 narrow header selection. */
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef WCRT_C89
#ifdef LLONG_MAX
#error WCRT_C89 must suppress long-long limits in C++
#endif
#ifdef va_copy
#error WCRT_C89 must suppress va_copy in C++
#endif
#else
#ifndef va_copy
#error C++11 and later require the existing va_copy interface
#endif
static_assert(LLONG_MAX == 9223372036854775807LL, "long-long limit");
static_assert(sizeof(lldiv_t) == 16, "long-long quotient/remainder ABI");
static_assert(sizeof(long double) == 8, "binary64 runtime ABI");
static_assert(alignof(max_align_t) >= alignof(long long), "integer alignment");
static_assert(alignof(max_align_t) >= alignof(long double), "floating alignment");
static_assert(alignof(max_align_t) >= alignof(void *), "pointer alignment");
static_assert(__is_trivial(max_align_t) && __is_standard_layout(max_align_t), "alignment type properties");
#if defined(__SIZEOF_INT128__)
__extension__ typedef __int128 probe_int128;
static_assert(alignof(max_align_t) >= alignof(probe_int128), "extended integer alignment");
#endif
#if defined(__SIZEOF_FLOAT128__)
static_assert(alignof(max_align_t) >= alignof(__float128), "extended scalar alignment");
#endif
static long double (*convert_long_double)(const char *, char **) = strtold;
static int (*classify_blank)(int) = isblank;
static int (*format_bounded)(char *, size_t, const char *, ...) = snprintf;
static void (*immediate_exit)(int) = _Exit;
void check_narrow_declarations()
{
    (void)convert_long_double;
    (void)classify_blank;
    (void)format_bounded;
    (void)immediate_exit;
}
#endif
