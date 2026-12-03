/** @file math-classification.c @brief Checks MSVCRT binary32 and binary64
 * classifiers. */

#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <wcrt/ms_types.h>

int main(void)
{
    static const struct {
        wcrt_ms_uint64 bits;
        short classification;
    } doubles[] = {
        {0x0000000000000000ULL, 0}, {0x8000000000000000ULL, 0},
        {0x0000000000000001ULL, -2}, {0x800fffffffffffffULL, -2},
        {0x0010000000000000ULL, -1}, {0xffefffffffffffffULL, -1},
        {0x7ff0000000000000ULL, 1}, {0xfff0000000000000ULL, 1},
        {0x7ff8000000000013ULL, 2}, {0xfff0000000000001ULL, 2}
    };
    static const struct {
        unsigned int bits;
        short classification;
    } floats[] = {
        {0x00000000U, 0}, {0x80000000U, 0},
        {0x00000001U, -2}, {0x807fffffU, -2},
        {0x00800000U, -1}, {0xff7fffffU, -1},
        {0x7f800000U, 1}, {0xff800000U, 1},
        {0x7fc00013U, 2}, {0xff800001U, 2}
    };
    union { double number; wcrt_ms_uint64 bits; } binary64;
    union { float number; unsigned int bits; } binary32;
    size_t index;

    errno = EDOM;
    for (index = 0; index < sizeof(doubles) / sizeof(doubles[0]); ++index) {
        binary64.bits = doubles[index].bits;
        if (_dtest(&binary64.number) != doubles[index].classification ||
            binary64.bits != doubles[index].bits) return 1;
        if (_dclass(binary64.number) != doubles[index].classification ||
            _dsign(binary64.number) != (int)(binary64.bits >> 63)) return 2;
    }
    for (index = 0; index < sizeof(floats) / sizeof(floats[0]); ++index) {
        binary32.bits = floats[index].bits;
        if (_fdtest(&binary32.number) != floats[index].classification ||
            binary32.bits != floats[index].bits) return 3;
        if (_fdclass(binary32.number) != floats[index].classification) return 4;
    }
    return errno == EDOM ? 0 : 5;
}
