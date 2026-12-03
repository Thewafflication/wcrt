/** @file ms_stdio.h @brief Declares Microsoft-compatible stdio entry points. */
#ifndef WCRT_MS_STDIO_H
#define WCRT_MS_STDIO_H

#include <stdio.h>
#include <wcrt/ms_types.h>

struct __crt_locale_pointers;

#ifdef __cplusplus
extern "C" {
#endif

int __cdecl __stdio_common_vfprintf(wcrt_ms_uint64 options, FILE *stream,
    const char *format, struct __crt_locale_pointers *locale,
    va_list arguments);
int __cdecl __stdio_common_vsprintf(wcrt_ms_uint64 options, char *buffer,
    size_t capacity, const char *format, struct __crt_locale_pointers *locale,
    va_list arguments);
int __cdecl __stdio_common_vsprintf_s(wcrt_ms_uint64 options, char *buffer,
    size_t capacity, const char *format, struct __crt_locale_pointers *locale,
    va_list arguments);
int __cdecl __stdio_common_vswprintf(wcrt_ms_uint64 options, wchar_t *buffer,
    size_t capacity, const wchar_t *format,
    struct __crt_locale_pointers *locale, va_list arguments);

int __cdecl _get_printf_count_output(void);
int __cdecl _set_printf_count_output(int enable);

#ifdef __cplusplus
}
#endif

#endif
