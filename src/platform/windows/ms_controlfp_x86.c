/** @file ms_controlfp_x86.c @brief Implements Microsoft x86 floating-point
 * controls. */
#if defined(__i386__)

#include <errno.h>
#include <float.h>
#include <stdint.h>
#include <stdlib.h>

#define WCRT_WINAPI __attribute__((stdcall))
#define WCRT_X87_EXCEPTIONS 0x003fU
#define WCRT_X87_PRECISION 0x0300U
#define WCRT_X87_ROUND 0x0c00U
#define WCRT_X87_INFINITY 0x1000U
#define WCRT_SSE_ROUND 0x6000U
#define WCRT_SSE_EXCEPTIONS 0x1f80U
#define WCRT_SSE_DAZ 0x0040U
#define WCRT_SSE_FTZ 0x8000U
#define WCRT_SHARED_CONTROL (_MCW_EM | _MCW_RC)
#define WCRT_MS_CONTROL (WCRT_SHARED_CONTROL | _MCW_PC | _MCW_IC | _MCW_DN)
#define WCRT_PF_XMMI64_INSTRUCTIONS_AVAILABLE 10UL

__declspec(dllimport) int WCRT_WINAPI IsProcessorFeaturePresent(
    unsigned long feature);

static const unsigned int wcrt_exception_masks[] = {_EM_INVALID, _EM_DENORMAL,
    _EM_ZERODIVIDE, _EM_OVERFLOW, _EM_UNDERFLOW, _EM_INEXACT};

static unsigned int wcrt_ms_exception_masks(unsigned int native)
{
    unsigned int mask = 0;
    unsigned int bit;
    for (bit = 0; bit < 6; ++bit) {
        if (native & (1U << bit)) mask |= wcrt_exception_masks[bit];
    }
    return mask;
}

static unsigned int wcrt_native_exception_masks(unsigned int microsoft)
{
    unsigned int mask = 0;
    unsigned int bit;
    for (bit = 0; bit < 6; ++bit) {
        if (microsoft & wcrt_exception_masks[bit]) mask |= 1U << bit;
    }
    return mask;
}

static unsigned int wcrt_ms_x87_control(unsigned short control)
{
    static const unsigned int precision[] = {_PC_24, _PC_24, _PC_53, _PC_64};
    return wcrt_ms_exception_masks(control) |
           ((control & WCRT_X87_ROUND) >> 2) |
           precision[(control & WCRT_X87_PRECISION) >> 8] |
           (control & WCRT_X87_INFINITY ? _IC_AFFINE : _IC_PROJECTIVE);
}

static unsigned short wcrt_x87_control_from_ms(unsigned short old,
    unsigned int microsoft, unsigned int mask)
{
    unsigned int updated = old;
    if (mask & _MCW_EM)
        updated = (updated & ~WCRT_X87_EXCEPTIONS) |
                  wcrt_native_exception_masks(microsoft);
    if (mask & _MCW_RC)
        updated = (updated & ~WCRT_X87_ROUND) | ((microsoft & _MCW_RC) << 2);
    if (mask & _MCW_PC) {
        unsigned int precision = microsoft & _MCW_PC;
        updated = (updated & ~WCRT_X87_PRECISION) |
                  (precision == _PC_53      ? 0x0200U
                      : precision == _PC_64 ? 0x0300U
                                            : 0U);
    }
    if (mask & _MCW_IC)
        updated = (updated & ~WCRT_X87_INFINITY) |
                  (microsoft & _IC_AFFINE ? WCRT_X87_INFINITY : 0U);
    return (unsigned short)updated;
}

static unsigned int wcrt_ms_sse_control(unsigned int control)
{
    unsigned int denormals = control & (WCRT_SSE_DAZ | WCRT_SSE_FTZ);
    unsigned int bits = wcrt_ms_exception_masks(control >> 7) |
                        ((control & WCRT_SSE_ROUND) >> 5);
    if (denormals == (WCRT_SSE_DAZ | WCRT_SSE_FTZ)) return bits | _DN_FLUSH;
    if (denormals == WCRT_SSE_DAZ)
        return bits | _DN_FLUSH_OPERANDS_SAVE_RESULTS;
    if (denormals == WCRT_SSE_FTZ)
        return bits | _DN_SAVE_OPERANDS_FLUSH_RESULTS;
    return bits;
}

static unsigned int wcrt_sse_denormal_mask(void)
{
    /* FXSAVE requires 16-byte alignment. MXCSR_MASK is at offset 28. */
    unsigned int storage[132];
    unsigned int *state =
        (unsigned int *)(((uintptr_t)storage + 15U) & ~(uintptr_t)15U);
    __asm__ volatile ("fxsave (%0)" : : "r" (state) : "memory");
    return state[7] ? state[7] : 0xffbfU;
}

static unsigned int wcrt_sse_control_from_ms(unsigned int old,
    unsigned int microsoft, unsigned int mask)
{
    static const unsigned int denormal_bits[] = {0, WCRT_SSE_DAZ | WCRT_SSE_FTZ,
        WCRT_SSE_DAZ, WCRT_SSE_FTZ};
    unsigned int updated = old;
    if (mask & _MCW_EM)
        updated = (updated & ~WCRT_SSE_EXCEPTIONS) |
                  (wcrt_native_exception_masks(microsoft) << 7);
    if (mask & _MCW_RC)
        updated = (updated & ~WCRT_SSE_ROUND) | ((microsoft & _MCW_RC) << 5);
    if (mask & _MCW_DN)
        updated = (updated & ~(WCRT_SSE_DAZ | WCRT_SSE_FTZ)) |
                  (denormal_bits[(microsoft & _MCW_DN) >> 24] &
                      wcrt_sse_denormal_mask());
    return updated;
}

int __cdecl _controlfp_s(
    unsigned int *current, unsigned int value, unsigned int mask)
{
    unsigned short x87;
    unsigned int sse;
    unsigned int x87_control;
    unsigned int sse_control = 0;
    int invalid;
    int has_sse =
        IsProcessorFeaturePresent(WCRT_PF_XMMI64_INSTRUCTIONS_AVAILABLE);

    mask &= ~_EM_DENORMAL;
    invalid = (value & mask & ~WCRT_MS_CONTROL) != 0;
    if (invalid) mask = 0;
    mask &= WCRT_MS_CONTROL;

    __asm__ volatile ("fnstcw %0" : "=m" (x87));
    x87_control = wcrt_ms_x87_control(x87);
    if (mask & ~_MCW_DN) {
        unsigned short updated = wcrt_x87_control_from_ms(x87,
            (x87_control & ~mask) | (value & mask), mask);
        if (updated != x87) __asm__ volatile ("fldcw %0" : : "m" (updated));
        x87_control = wcrt_ms_x87_control(updated);
    }
    if (has_sse) {
        __asm__ volatile ("stmxcsr %0" : "=m" (sse));
        sse_control = wcrt_ms_sse_control(sse);
        if (mask & (WCRT_SHARED_CONTROL | _MCW_DN)) {
            unsigned int updated = wcrt_sse_control_from_ms(sse,
                (sse_control & ~mask) | (value & mask), mask);
            if (updated != sse) __asm__ volatile("ldmxcsr %0" : : "m"(updated));
            sse_control = wcrt_ms_sse_control(updated);
        }
        if ((x87_control ^ sse_control) & WCRT_SHARED_CONTROL)
            sse_control |= _EM_AMBIGUOUS;
    }
    if (current) *current = x87_control | sse_control;
    if (invalid) {
        errno = EINVAL;
        _invalid_parameter_noinfo();
        return EINVAL;
    }
    return 0;
}

#endif
