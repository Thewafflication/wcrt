/** @file gnu_crt.h @brief Selected C ABI entry points used by GNU runtime archives. */
#ifndef WCRT_GNU_CRT_H
#define WCRT_GNU_CRT_H

#include <stdio.h>

struct _stat64;

#ifdef __cplusplus
extern "C" {
#endif

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
FILE *__cdecl __acrt_iob_func(unsigned int index);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
int __cdecl ___mb_cur_max_func(void);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
int __cdecl fseeko64(FILE *stream, wcrt_ms_int64 offset, int origin);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
wcrt_ms_int64 __cdecl ftello64(FILE *stream);

int __cdecl fstat64(int descriptor, struct _stat64 *result);
int __cdecl ftruncate64(int descriptor, wcrt_ms_int64 size);
wcrt_ms_int64 __cdecl lseek64(int descriptor, wcrt_ms_int64 offset, int origin);

int __cdecl __ms_vsnprintf(char *destination, size_t count,
    const char *format, va_list arguments);

void __cdecl _assert(const char *expression, const char *file, unsigned int line);

#ifdef __cplusplus
}
#endif

#endif
