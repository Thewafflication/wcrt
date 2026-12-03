/**
 * @file ms-libm-x86.c
 * @brief Checks the Microsoft x86 math ABI.
 */

#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

typedef void (__cdecl *register_entry)(void);

/* These prototypes name the exports. Calls use the registers below. */
void __cdecl _CIfmod(void);
void __cdecl _libm_sse2_atan_precise(void);
void __cdecl _libm_sse2_cos_precise(void);
void __cdecl _libm_sse2_exp_precise(void);
void __cdecl _libm_sse2_log10_precise(void);
void __cdecl _libm_sse2_log_precise(void);
void __cdecl _libm_sse2_pow_precise(void);
void __cdecl _libm_sse2_sin_precise(void);
void __cdecl _libm_sse2_sqrt_precise(void);
void __cdecl _libm_sse2_tan_precise(void);

static double call_sse(register_entry entry, double first, double second)
{
    double output;
    __asm__ volatile(
        "movsd %1, %%xmm0\n\tmovsd %2, %%xmm1\n\tcall *%3\n\tmovsd %%xmm0, %0"
        : "=m"(output)
        : "m"(first), "m"(second), "r"(entry)
        : "eax", "ecx", "edx", "cc", "memory");
    return output;
}

static double call_x87(register_entry entry, double first, double second)
{
    double output;
    __asm__ volatile ("fldl %1\n\tfldl %2\n\tcall *%3\n\tfstpl %0"
        : "=m" (output) : "m" (first), "m" (second), "r" (entry)
        : "eax", "ecx", "edx", "cc", "memory");
    return output;
}

static int invalid_calls;

static void __cdecl count_invalid(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    uintptr_t reserved)
{
    (void)expression;
    (void)function;
    (void)file;
    (void)line;
    (void)reserved;
    ++invalid_calls;
}

static int check_math(void)
{
    static const struct {
        register_entry entry;
        double first, second, result;
    } cases[] = {
        {_libm_sse2_atan_precise, 1.0, 0.0, 0.7853981633974483},
        {_libm_sse2_cos_precise, 0.5, 0.0, 0.8775825618903727},
        {_libm_sse2_exp_precise, 1.0, 0.0, 2.7182818284590452},
        {_libm_sse2_log10_precise, 1000.0, 0.0, 3.0},
        {_libm_sse2_log_precise, 2.0, 0.0, 0.6931471805599453},
        {_libm_sse2_pow_precise, -2.0, 3.0, -8.0},
        {_libm_sse2_sin_precise, 0.5, 0.0, 0.4794255386042030},
        {_libm_sse2_sqrt_precise, 9.0, 0.0, 3.0},
        {_libm_sse2_tan_precise, 0.5, 0.0, 0.5463024898437905}
    };
    union {
        unsigned long long bits;
        double value;
    } inf = {0x7ff0000000000000ULL};
    unsigned int i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        double observed;
        errno = EINVAL;
        observed = call_sse(cases[i].entry, cases[i].first, cases[i].second);
        if (!(fabs(observed - cases[i].result) < 2e-15) || errno != EINVAL)
            return 1 + i;
    }
    errno = EINVAL;
    if (call_x87(_CIfmod, 7.0, 3.0) != 1.0 ||
        call_x87(_CIfmod, -8.0, 3.0) != -2.0 || errno != EINVAL)
        return 10;
    if (_dclass(call_x87(_CIfmod, 4.0, 0.0)) != 2 || errno != EDOM) return 11;
    if (_dclass(call_sse(_libm_sse2_sqrt_precise, -1.0, 0.0)) != 2 ||
        errno != EDOM)
        return 12;
    if (_dclass(call_sse(_libm_sse2_cos_precise, inf.value, 0.0)) != 2 ||
        errno != EDOM)
        return 13;
    if (call_sse(_libm_sse2_log_precise, 0.0, 0.0) != -inf.value ||
        errno != ERANGE)
        return 14;
    if (call_sse(_libm_sse2_exp_precise, 1000.0, 0.0) != inf.value ||
        errno != ERANGE)
        return 15;
    errno = EINVAL;
    if (call_sse(_libm_sse2_exp_precise, -1000.0, 0.0) != 0.0 ||
        errno != EINVAL)
        return 16;
    if (_dclass(call_sse(_libm_sse2_pow_precise, -2.0, 0.5)) != 2 ||
        errno != EDOM)
        return 17;
    if (call_sse(_libm_sse2_pow_precise, 0.0, -2.0) != inf.value ||
        errno != ERANGE)
        return 18;
    return 0;
}

static int check_control(void)
{
    unsigned short x87;
    unsigned int sse;
    unsigned int controls;
    const unsigned int round_down = 0x3f80U;
    double down;
    double up;
    _invalid_parameter_handler previous =
        _set_invalid_parameter_handler(count_invalid);
    if (_controlfp_s(&controls, 0, 0) || controls != (_PC_53 | _MCW_EM))
        return 20;
    __asm__ volatile ("ldmxcsr %0" : : "m" (round_down));
    if (_controlfp_s(&controls, 0, 0) ||
        controls != (_PC_53 | _MCW_EM | _RC_DOWN | _EM_AMBIGUOUS))
        return 21;
    down = call_sse(_libm_sse2_sqrt_precise, 2.0, 0.0);
    (void)call_sse(_libm_sse2_log_precise, 2.0, 0.0);
    __asm__ volatile ("fnstcw %0" : "=m" (x87));
    if (x87 != 0x027fU) return 22;
    if (_controlfp_s(NULL, _RC_UP, _MCW_RC)) return 23;
    up = call_sse(_libm_sse2_sqrt_precise, 2.0, 0.0);
    if (!(down < up)) return 24;
    if (_controlfp_s(
            &controls, _PC_24 | _IC_AFFINE, _MCW_PC | _MCW_IC | _EM_DENORMAL) ||
        controls != (_PC_24 | _IC_AFFINE | _MCW_EM | _RC_UP))
        return 25;
    if (!(fabs(call_sse(_libm_sse2_exp_precise, 1.0, 0.0) -
               2.7182818284590452) < 1e-13))
        return 29;
    if (_controlfp_s(&controls, _DN_SAVE_OPERANDS_FLUSH_RESULTS, _MCW_DN) ||
        (controls & _MCW_DN) != _DN_SAVE_OPERANDS_FLUSH_RESULTS) return 26;
    __asm__ volatile ("fnstcw %0" : "=m" (x87));
    __asm__ volatile ("stmxcsr %0" : "=m" (sse));
    if (x87 != 0x187fU || (sse & ~0x3fU) != 0xdf80U) return 27;
    errno = 0;
    if (_controlfp_s(&controls, 0x4000U, 0x4000U) != EINVAL ||
        errno != EINVAL || invalid_calls != 1 ||
        controls != (_PC_24 | _IC_AFFINE | _MCW_EM | _RC_UP |
                        _DN_SAVE_OPERANDS_FLUSH_RESULTS))
        return 28;
    _set_invalid_parameter_handler(previous);
    return 0;
}

int main(void)
{
    unsigned short old_x87;
    unsigned int old_sse;
    const unsigned short initial_x87 = 0x027fU;
    const unsigned int initial_sse = 0x1f80U;
    int status;
    __asm__ volatile ("fnstcw %0" : "=m" (old_x87));
    __asm__ volatile ("stmxcsr %0" : "=m" (old_sse));
    __asm__ volatile ("fldcw %0" : : "m" (initial_x87));
    __asm__ volatile ("ldmxcsr %0" : : "m" (initial_sse));
    status = check_math();
    if (!status) status = check_control();
    __asm__ volatile ("fldcw %0" : : "m" (old_x87));
    __asm__ volatile ("ldmxcsr %0" : : "m" (old_sse));
    return status;
}
