/** @file ms_except_x86.c @brief Implements the Microsoft x87 unary math
 * exception bridge. */
#if defined(__i386__)

#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../../internal/ms_math.h"

#define WCRT_WINAPI __attribute__((stdcall))
#define WCRT_EXCEPT_OVERFLOW 0x01U
#define WCRT_EXCEPT_UNDERFLOW 0x02U
#define WCRT_EXCEPT_ZERO_DIVIDE 0x04U
#define WCRT_EXCEPT_INVALID 0x08U
#define WCRT_EXCEPT_INEXACT 0x10U
#define WCRT_EXCEPT_TOTAL_LOSS 0x20U
#define WCRT_X87_EXPONENT_ADJUST 1536
#define WCRT_BINARY64_FRACTION 0x000fffffffffffffULL
#define WCRT_BINARY64_SIGN 0x8000000000000000ULL

__declspec(dllimport) void *WCRT_WINAPI GetModuleHandleA(const char *name);
__declspec(dllimport) void *WCRT_WINAPI GetProcAddress(void *module,
    const char *name);

union wcrt_fp64 {
    double value;
    unsigned long long bits;
};

/* Windows x86 _FPIEEE_RECORD. The value union is 16 bytes, and the
 * record and each value start on a 16-byte boundary in the SDK ABI. */
struct wcrt_ieee_value {
    double fp64;
    unsigned char other_value_bytes[8];
    unsigned int attributes;
    unsigned char padding[12];
};

struct wcrt_ieee_record {
    unsigned int mode;
    unsigned int cause;
    unsigned int enable;
    unsigned int status;
    struct wcrt_ieee_value operand_one;
    struct wcrt_ieee_value operand_two;
    struct wcrt_ieee_value result;
};

static unsigned int wcrt_except_flags(unsigned int flags)
{
    unsigned int result = 0;
    if (flags & WCRT_EXCEPT_OVERFLOW) result |= FE_OVERFLOW;
    if (flags & WCRT_EXCEPT_UNDERFLOW) result |= FE_UNDERFLOW;
    if (flags & WCRT_EXCEPT_ZERO_DIVIDE) result |= FE_DIVBYZERO;
    if (flags & WCRT_EXCEPT_INVALID) result |= FE_INVALID;
    if (flags & WCRT_EXCEPT_INEXACT) result |= FE_INEXACT;
    return result;
}

static unsigned int wcrt_ieee_flags(unsigned int flags)
{
    unsigned int result = 0;
    if (flags & FE_INEXACT) result |= 1U;
    if (flags & FE_UNDERFLOW) result |= 2U;
    if (flags & FE_OVERFLOW) result |= 4U;
    if (flags & FE_DIVBYZERO) result |= 8U;
    if (flags & FE_INVALID) result |= 16U;
    return result;
}

static unsigned long wcrt_ieee_status(unsigned int unmasked)
{
    if (unmasked & FE_INVALID) return 0xc0000090UL;
    if (unmasked & FE_DIVBYZERO) return 0xc000008eUL;
    if (unmasked & FE_OVERFLOW) return 0xc0000091UL;
    if (unmasked & FE_UNDERFLOW) return 0xc0000093UL;
    return 0xc000008fUL;
}

static double wcrt_masked_overflow(double result, unsigned int control)
{
    union wcrt_fp64 rounded;
    unsigned long long sign;
    unsigned int round = control & 0x0c00U;
    int finite;
    rounded.value = result;
    sign = rounded.bits & WCRT_BINARY64_SIGN;
    finite = round == 0x0c00U || (round == 0x0400U && !sign) ||
             (round == 0x0800U && sign);
    rounded.bits =
        sign | (finite ? 0x7fefffffffffffffULL : 0x7ff0000000000000ULL);
    return rounded.value;
}

static double wcrt_masked_underflow(double result, unsigned int *pending)
{
    union wcrt_fp64 rounded;
    unsigned long long fraction;
    unsigned long long sign;
    unsigned long long shortened;
    int shift;
    int exponent;
    rounded.value = result;
    sign = rounded.bits & WCRT_BINARY64_SIGN;
    exponent = (int)((rounded.bits >> 52) & 0x7ffULL);
    fraction = rounded.bits & WCRT_BINARY64_FRACTION;
    if ((exponent == 0 && fraction == 0) || exponent == 0x7ff) return result;
    if (exponent != 0) fraction |= 1ULL << 52;
    else exponent = 1;
    exponent -= WCRT_X87_EXPONENT_ADJUST;
    if (exponent > 0) {
        *pending &= ~FE_UNDERFLOW;
        rounded.bits = sign | ((unsigned long long)exponent << 52) |
            (fraction & WCRT_BINARY64_FRACTION);
        return rounded.value;
    }
    shift = 1 - exponent;
    shortened = shift < 53 ? fraction >> shift : 0;
    if ((shift >= 53 || (shortened << shift) != fraction) ||
        (*pending & FE_INEXACT))
        *pending |= FE_UNDERFLOW | FE_INEXACT;
    else
        *pending &= ~FE_UNDERFLOW;
    rounded.bits = sign | shortened;
    return rounded.value;
}

static double wcrt_ieee_raise(unsigned int flags, unsigned int unmasked,
    int operation, double argument, double result, unsigned short control)
{
    typedef void (WCRT_WINAPI *raise_exception)(unsigned long, unsigned long,
        unsigned long, const uintptr_t *);
    static const unsigned int precision[] = {2, 0, 1, 0};
    unsigned char space[sizeof(struct wcrt_ieee_record) + 15];
    struct wcrt_ieee_record *record = (struct wcrt_ieee_record *)
        (((uintptr_t)space + 15U) & ~(uintptr_t)15U);
    uintptr_t pointer = (uintptr_t)record;
    void *kernel = GetModuleHandleA("kernel32.dll");
    raise_exception notify = kernel ?
        (raise_exception)GetProcAddress(kernel, "RaiseException") : NULL;
    memset(record, 0, sizeof(*record));
    record->mode = ((unsigned int)operation & 0xfffU) << 5 |
        precision[(control >> 8) & 3U] << 2 | ((control >> 10) & 3U);
    record->cause = wcrt_ieee_flags(flags);
    record->enable = wcrt_ieee_flags(~control);
    record->status = wcrt_ieee_flags((unsigned int)fetestexcept(FE_ALL_EXCEPT));
    record->operand_one.fp64 = argument;
    record->operand_one.attributes = 3U; /* Valid binary64 value. */
    record->result.fp64 = result;
    record->result.attributes = 3U;
    if (notify) notify(wcrt_ieee_status(unmasked), 0, 1, &pointer);
    return record->result.fp64;
}

double __cdecl _except1(unsigned int flags, int operation, double argument,
    double result, unsigned int control_word)
{
    static char *const names[] = {
        "unknown", "add", "subtract", "multiply", "divide", "sqrt", "remainder",
        "compare", "convert", "round", "trunc", "floor", "ceil", "acos", "asin",
        "atan", "atan2", "cabs", "cos", "cosh", "exp", "fabs", "fmod", "frexp",
        "hypot", "ldexp", "log", "log10", "modf", "pow", "sin", "sinh", "tan",
        "tanh", "_y0", "_y1", "_yn", "_logb", "_nextafter", "negate"
    };
    unsigned short control = (unsigned short)control_word;
    unsigned int floating = wcrt_except_flags(flags);
    unsigned int unmasked = floating & ~control;
    unsigned int pending = floating & control;
    int type = 0;

    if ((pending & (FE_INVALID | FE_DIVBYZERO)) == 0) {
        if (pending & FE_OVERFLOW) {
            result = wcrt_masked_overflow(result, control);
            pending |= FE_INEXACT & control;
        } else if (pending & FE_UNDERFLOW) {
            result = wcrt_masked_underflow(result, &pending);
            pending &= control;
        }
    }
    if (pending) feraiseexcept((int)pending);
    if (unmasked)
        result = wcrt_ieee_raise(
            floating, unmasked, operation, argument, result, control);

    if (flags & WCRT_EXCEPT_TOTAL_LOSS) type = _TLOSS;
    else if (flags & WCRT_EXCEPT_INVALID) type = _DOMAIN;
    else if (flags & WCRT_EXCEPT_ZERO_DIVIDE) type = _SING;
    else if (flags & WCRT_EXCEPT_OVERFLOW) type = _OVERFLOW;
    else if (flags & WCRT_EXCEPT_UNDERFLOW) type = _UNDERFLOW;
    if (type) {
        if ((unsigned int)operation >= sizeof(names) / sizeof(names[0]))
            operation = 0;
        result = __wcrt_ms_x86_math_exception(
            names[operation], type, argument, result);
    }
    __asm__ volatile ("fldcw %0" : : "m" (control));
    return result;
}

#endif
