/** @file gnu_crt.h @brief Selected C ABI entry points used by GNU runtime archives. */
#ifndef WCRT_GNU_CRT_H
#define WCRT_GNU_CRT_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
FILE *__cdecl __acrt_iob_func(unsigned int index);

int __cdecl __ms_vsnprintf(char *destination, size_t count,
    const char *format, va_list arguments);

void __cdecl _assert(const char *expression, const char *file, unsigned int line);

#ifdef __cplusplus
}
#endif

#endif
