/**
 * @file limits.h
 * @brief Defines C89 integer limits for the Windows TinyCC ABI.
 */

#ifndef WCRT_LIMITS_H
#define WCRT_LIMITS_H

/** @name Character limits */
/** @{ */
#define CHAR_BIT 8
#define SCHAR_MIN (-127 - 1)
#define SCHAR_MAX 127
#define UCHAR_MAX 255U
#define CHAR_MIN SCHAR_MIN
#define CHAR_MAX SCHAR_MAX
#define MB_LEN_MAX 1
/** @} */

/** @brief Traditional Windows maximum path length including drive syntax. */
#define MAX_PATH 260
#if defined(WCRT_POSIX)
/** @brief Selected POSIX path buffer limit on the Windows narrow-path ABI. */
#define PATH_MAX MAX_PATH
#endif

/** @name Short-integer limits */
/** @{ */
#define SHRT_MIN (-32767 - 1)
#define SHRT_MAX 32767
#define USHRT_MAX 65535U
/** @} */

/** @name Integer limits */
/** @{ */
#define INT_MIN (-2147483647 - 1)
#define INT_MAX 2147483647
#define UINT_MAX 4294967295U
/** @} */

/** @name Long-integer limits */
/** @{ */
#define LONG_MIN (-2147483647L - 1L)
#define LONG_MAX 2147483647L
#define ULONG_MAX 4294967295UL
/** @} */

/** @name Microsoft 64-bit integer limits */
/** @{ */
#if defined(_MSC_VER)
#define _I64_MAX 9223372036854775807i64
#define _UI64_MAX 18446744073709551615ui64
#else
#define _I64_MAX 9223372036854775807LL
#define _UI64_MAX 18446744073709551615ULL
#endif
#define _I64_MIN (-_I64_MAX - 1)
/** @} */

#if !defined(WCRT_C89) && \
    ((defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
     (defined(__cplusplus) && __cplusplus >= 201103L))
/** @name C99 long-long limits */
/** @{ */
#define LLONG_MIN (-9223372036854775807LL - 1LL)
#define LLONG_MAX 9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL
/** @} */
#endif

#endif
