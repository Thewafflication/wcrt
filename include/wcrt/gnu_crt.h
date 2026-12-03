/** @file gnu_crt.h @brief Selected C ABI entry points used by GNU runtime
 * archives. */
#ifndef WCRT_GNU_CRT_H
#define WCRT_GNU_CRT_H

#include <stdio.h>

struct _stat64;

#pragma pack(push, 8)
struct _wdirent {
    long d_ino;
    unsigned short d_reclen;
    unsigned short d_namlen;
    wchar_t d_name[260];
};
#pragma pack(pop)

typedef struct wcrt_wdirectory _WDIR;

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

_WDIR *__cdecl _wopendir(const wchar_t *path);
struct _wdirent *__cdecl _wreaddir(_WDIR *directory);
int __cdecl _wclosedir(_WDIR *directory);

size_t __cdecl strnlen(const char *text, size_t capacity);
size_t __cdecl wcsnlen(const wchar_t *text, size_t capacity);

int __cdecl __ms_vsnprintf(char *destination, size_t count,
    const char *format, va_list arguments);

void __cdecl _assert(
    const char *expression, const char *file, unsigned int line);

#ifdef __cplusplus
}
#endif

#endif
