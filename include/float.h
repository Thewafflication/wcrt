/**
 * @file float.h
 * @brief Defines the C89 floating-point model and limits for TinyCC.
 */

#ifndef WCRT_FLOAT_H
#define WCRT_FLOAT_H

/** @name Common floating-point model */
/** @{ */
#define FLT_RADIX 2
#define FLT_ROUNDS 1
/** @} */

#if !defined(WCRT_C89) && defined(__STDC_VERSION__) && \
    __STDC_VERSION__ >= 199901L
/** @name C99 floating-point evaluation model */
/** @{ */
#define DECIMAL_DIG 17
#define FLT_EVAL_METHOD 0
/** @} */
#endif

/** @name Binary32 float model and limits */
/** @{ */
#define FLT_MANT_DIG 24
#define FLT_DIG 6
#define FLT_EPSILON 1.19209290e-07F
#define FLT_MIN_EXP (-125)
#define FLT_MIN 1.17549435e-38F
#define FLT_MIN_10_EXP (-37)
#define FLT_MAX_EXP 128
#define FLT_MAX 3.40282346638528859811704183484516925440e+38F
#define FLT_MAX_10_EXP 38
/** @} */

/** @name Binary64 double model and limits */
/** @{ */
#define DBL_MANT_DIG 53
#define DBL_DIG 15
#define DBL_EPSILON 2.2204460492503131e-16
#define DBL_MIN_EXP (-1021)
#define DBL_MIN 2.2250738585072014e-308
#define DBL_MIN_10_EXP (-307)
#define DBL_MAX_EXP 1024
#define DBL_MAX 1.7976931348623157e+308
#define DBL_MAX_10_EXP 308
/** @} */

#if !defined(WCRT_C89) && (defined(__i386__) || defined(_M_IX86))
/* Microsoft x86 floating-point control masks and settings. */
#define _MCW_EM 0x0008001fU
#define _EM_INVALID 0x00000010U
#define _EM_DENORMAL 0x00080000U
#define _EM_ZERODIVIDE 0x00000008U
#define _EM_OVERFLOW 0x00000004U
#define _EM_UNDERFLOW 0x00000002U
#define _EM_INEXACT 0x00000001U
#define _EM_AMBIGUOUS 0x80000000U
#define _MCW_RC 0x00000300U
#define _RC_NEAR 0x00000000U
#define _RC_DOWN 0x00000100U
#define _RC_UP 0x00000200U
#define _RC_CHOP 0x00000300U
#define _MCW_PC 0x00030000U
#define _PC_64 0x00000000U
#define _PC_53 0x00010000U
#define _PC_24 0x00020000U
#define _MCW_IC 0x00040000U
#define _IC_PROJECTIVE 0x00000000U
#define _IC_AFFINE 0x00040000U
#define _MCW_DN 0x03000000U
#define _DN_SAVE 0x00000000U
#define _DN_FLUSH 0x01000000U
#define _DN_FLUSH_OPERANDS_SAVE_RESULTS 0x02000000U
#define _DN_SAVE_OPERANDS_FLUSH_RESULTS 0x03000000U

#ifdef __cplusplus
extern "C" {
#endif
int __cdecl _controlfp_s(
    unsigned int *current, unsigned int value, unsigned int mask);
#ifdef __cplusplus
}
#endif
#endif

/** @name TinyCC long-double model and limits */
/** @{ */
#if defined(_WIN32)
/* TinyCC uses the Windows binary64 ABI for long double on every target. */
#define LDBL_MANT_DIG 53
#define LDBL_DIG 15
#define LDBL_EPSILON 2.2204460492503131e-16L
#define LDBL_MIN_EXP (-1021)
#define LDBL_MIN 2.2250738585072014e-308L
#define LDBL_MIN_10_EXP (-307)
#define LDBL_MAX_EXP 1024
#define LDBL_MAX 1.7976931348623157e+308L
#define LDBL_MAX_10_EXP 308
#elif defined(__i386__) || defined(__x86_64__)
#define LDBL_MANT_DIG 64
#define LDBL_DIG 18
#define LDBL_EPSILON 1.08420217248550443401e-19L
#define LDBL_MIN_EXP (-16381)
#define LDBL_MIN 3.36210314311209350626e-4932L
#define LDBL_MIN_10_EXP (-4931)
#define LDBL_MAX_EXP 16384
#define LDBL_MAX 1.18973149535723176502e+4932L
#define LDBL_MAX_10_EXP 4932
#elif defined(__aarch64__) || defined(__riscv)
#define LDBL_MANT_DIG 113
#define LDBL_DIG 33
#define LDBL_EPSILON 1.92592994438723585305597794258492732e-34L
#define LDBL_MIN_EXP (-16381)
#define LDBL_MIN 3.36210314311209350626267781732175260e-4932L
#define LDBL_MIN_10_EXP (-4931)
#define LDBL_MAX_EXP 16384
#define LDBL_MAX 1.18973149535723176508575932662800702e+4932L
#define LDBL_MAX_10_EXP 4932
#else
#define LDBL_MANT_DIG 53
#define LDBL_DIG 15
#define LDBL_EPSILON 2.2204460492503131e-16L
#define LDBL_MIN_EXP (-1021)
#define LDBL_MIN 2.2250738585072014e-308L
#define LDBL_MIN_10_EXP (-307)
#define LDBL_MAX_EXP 1024
#define LDBL_MAX 1.7976931348623157e+308L
#define LDBL_MAX_10_EXP 308
#endif
/** @} */

#endif
