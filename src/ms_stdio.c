/** @file ms_stdio.c @brief Implements Microsoft formatted-output entry points.
 */

#include <errno.h>
#include <fenv.h>
#include <stdlib.h>
#include <wcrt/ms_stdio.h>

#include "internal/file.h"
#include "internal/lock.h"
#include "internal/ms_stdio.h"

static struct wcrt_lock wcrt_printf_count_lock;
static int wcrt_printf_count_enabled;

errno_t __cdecl _get_stream_buffer_pointers(FILE *stream, char ***base,
    char ***position, int **available)
{
    if (stream == NULL) {
        errno = EINVAL;
        _invalid_parameter_noinfo();
        return EINVAL;
    }
    if (base) *base = &stream->buffer_base;
    if (position) *position = &stream->buffer_position;
    if (available) *available = &stream->buffer_available;
    return 0;
}

int __cdecl _get_printf_count_output(void)
{
    int setting = 0;
    if (__wcrt_lock_acquire(&wcrt_printf_count_lock) == 0) {
        setting = wcrt_printf_count_enabled;
        __wcrt_lock_release(&wcrt_printf_count_lock);
    }
    return setting;
}

int __cdecl _set_printf_count_output(int enable)
{
    int previous = 0;
    if (__wcrt_lock_acquire(&wcrt_printf_count_lock) == 0) {
        previous = wcrt_printf_count_enabled;
        wcrt_printf_count_enabled = enable != 0;
        __wcrt_lock_release(&wcrt_printf_count_lock);
    }
    return previous;
}

static enum wcrt_format_rounding wcrt_printf_rounding(wcrt_ms_uint64 flags)
{
    if (!(flags & WCRT_PRINTF_STANDARD_ROUNDING)) return WCRT_FORMAT_HALF_UP;
    switch (fegetround()) {
        case FE_DOWNWARD: return WCRT_FORMAT_DOWNWARD;
        case FE_UPWARD: return WCRT_FORMAT_UPWARD;
        case FE_TOWARDZERO: return WCRT_FORMAT_TOWARD_ZERO;
        default: return WCRT_FORMAT_HALF_EVEN;
    }
}

static int wcrt_printf_parameter_error(int error)
{
    errno = error;
    _invalid_parameter_noinfo();
    return -1;
}

int __cdecl __stdio_common_vfprintf(wcrt_ms_uint64 flags, FILE *stream,
    const char *format, struct __crt_locale_pointers *locale, va_list arguments)
{
    struct wcrt_ms_format options = {flags, wcrt_printf_rounding(flags),
        0, _get_printf_count_output()};
    struct wcrt_ms_format_output output = {0};
    int result;
    (void)locale; /* WCRT's supported locale is C. */
    if (stream == NULL || format == NULL)
        return wcrt_printf_parameter_error(EINVAL);
    output.stream = stream;
    result = __wcrt_vformat_ms_narrow(&output, &options, format, arguments);
    return output.invalid ? wcrt_printf_parameter_error(EINVAL) : result;
}

static void wcrt_finish_ms_character(void *buffer, size_t index, int wide)
{
    if (wide) ((wchar_t *)buffer)[index] = L'\0';
    else ((char *)buffer)[index] = '\0';
}

static int wcrt_finish_ms_buffer(struct wcrt_ms_format_output *output,
    wcrt_ms_uint64 flags, int result, int wide)
{
    void *buffer = output->buffer;
    size_t capacity = output->capacity;
    if (buffer == NULL) return result;

    if (flags & WCRT_PRINTF_LEGACY_NULL) {
        if (capacity == 0) return result == 0 ? 0 : -1;
        if (output->used < capacity)
            wcrt_finish_ms_character(buffer, output->used, wide);
        else if (output->overflow || (result >= 0 && (size_t)result > capacity))
            return -1;
    } else if (flags & WCRT_PRINTF_STANDARD_COUNT) {
        if (capacity != 0) {
            size_t end = output->used < capacity ? output->used : capacity - 1;
            wcrt_finish_ms_character(buffer, result < 0 ? 0 : end, wide);
        }
    } else {
        if (capacity == 0) return -1;
        if (output->used == capacity) {
            wcrt_finish_ms_character(buffer, capacity - 1, wide);
            return -2;
        }
        wcrt_finish_ms_character(buffer, output->used, wide);
    }
    return result;
}

static int wcrt_format_ms_buffer(wcrt_ms_uint64 flags, char *buffer,
    size_t capacity, const char *format, va_list arguments, int secure)
{
    struct wcrt_ms_format options = {flags, wcrt_printf_rounding(flags),
        secure, _get_printf_count_output()};
    struct wcrt_ms_format_output output = {0};
    int result;

    if (format == NULL || (buffer == NULL && capacity != 0) ||
        (secure && (buffer == NULL || capacity == 0))) {
        return wcrt_printf_parameter_error(EINVAL);
    }
    output.buffer = buffer;
    output.capacity = capacity;
    result = __wcrt_vformat_ms_narrow(&output, &options, format, arguments);
    if (output.invalid) wcrt_printf_parameter_error(EINVAL);
    result = wcrt_finish_ms_buffer(&output, flags, result, 0);
    if (secure && result < 0) {
        buffer[0] = '\0';
        if (result == -2) return wcrt_printf_parameter_error(ERANGE);
    }
    return result;
}

int __cdecl __stdio_common_vsprintf(wcrt_ms_uint64 flags, char *buffer,
    size_t capacity, const char *format, struct __crt_locale_pointers *locale,
    va_list arguments)
{
    (void)locale;
    return wcrt_format_ms_buffer(flags, buffer, capacity, format, arguments, 0);
}

int __cdecl __stdio_common_vsprintf_s(wcrt_ms_uint64 flags, char *buffer,
    size_t capacity, const char *format, struct __crt_locale_pointers *locale,
    va_list arguments)
{
    (void)locale;
    return wcrt_format_ms_buffer(flags, buffer, capacity, format, arguments, 1);
}

int __cdecl __stdio_common_vswprintf(wcrt_ms_uint64 flags, wchar_t *buffer,
    size_t capacity, const wchar_t *format,
    struct __crt_locale_pointers *locale, va_list arguments)
{
    struct wcrt_ms_format options = {flags, wcrt_printf_rounding(flags),
        0, _get_printf_count_output()};
    struct wcrt_ms_format_output output = {0};
    int result;
    (void)locale;
    if (format == NULL || (buffer == NULL && capacity != 0)) {
        return wcrt_printf_parameter_error(EINVAL);
    }
    output.buffer = buffer;
    output.capacity = capacity;
    result = __wcrt_vformat_ms_wide(&output, &options, format, arguments);
    if (output.invalid) wcrt_printf_parameter_error(EINVAL);
    return wcrt_finish_ms_buffer(&output, flags, result, 1);
}
