/** @file ms_stdio.h @brief Options shared by the Microsoft stdio entry points.
 */
#ifndef WCRT_INTERNAL_MS_STDIO_H
#define WCRT_INTERNAL_MS_STDIO_H

#include <stdio.h>
#include <wcrt/ms_types.h>

#define WCRT_PRINTF_LEGACY_NULL 1ULL
#define WCRT_PRINTF_STANDARD_COUNT 2ULL
#define WCRT_PRINTF_LEGACY_WIDE 4ULL
#define WCRT_PRINTF_LEGACY_MS 8ULL
#define WCRT_PRINTF_THREE_DIGIT_EXPONENT 16ULL
#define WCRT_PRINTF_STANDARD_ROUNDING 32ULL

enum wcrt_format_rounding {
    WCRT_FORMAT_HALF_EVEN,
    WCRT_FORMAT_HALF_UP,
    WCRT_FORMAT_TOWARD_ZERO,
    WCRT_FORMAT_UPWARD,
    WCRT_FORMAT_DOWNWARD
};

struct wcrt_ms_format {
    wcrt_ms_uint64 flags;
    enum wcrt_format_rounding rounding;
    int secure;
    int count_enabled;
};

struct wcrt_ms_format_output {
    FILE *stream;
    void *buffer;
    size_t capacity;
    size_t used;
    int overflow;
    int invalid;
};

struct wcrt_ms_counted_string {
    unsigned short length;
    unsigned short maximum_length;
    const void *buffer;
};

int __wcrt_vformat_ms_narrow(struct wcrt_ms_format_output *destination,
    const struct wcrt_ms_format *options, const char *format,
    va_list arguments);
int __wcrt_vformat_ms_wide(struct wcrt_ms_format_output *destination,
    const struct wcrt_ms_format *options, const wchar_t *format,
    va_list arguments);

#endif
