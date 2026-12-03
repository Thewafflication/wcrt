/**
 * @file stdlib.h
 * @brief Declares C89 general utility facilities.
 */

#ifndef WCRT_STDLIB_H
#define WCRT_STDLIB_H

#include <stddef.h>
#include <errno.h>
#include <wcrt/restrict.h>
#include <wcrt/ms_path.h>
#include <wcrt/ms_types.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#define MB_CUR_MAX ((size_t)1)

#ifndef _INVALID_PARAMETER_HANDLER_DEFINED
#define _INVALID_PARAMETER_HANDLER_DEFINED
typedef void(__cdecl *_invalid_parameter_handler)(
    const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, size_t);
#endif

/** @brief Microsoft narrow path and component buffer sizes. */
#define _MAX_PATH 260
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256

/** @brief Quotient and remainder from integer division. */
typedef struct { int quot; int rem; } div_t;
/** @brief Quotient and remainder from long integer division. */
typedef struct { long quot; long rem; } ldiv_t;

#if !defined(WCRT_C89) && \
    ((defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
     (defined(__cplusplus) && __cplusplus >= 201103L))
#include <wcrt/cpp_abi.h>
/** @brief Quotient and remainder from long-long integer division. */
typedef struct { long long quot; long long rem; } lldiv_t;
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Default translation for future opens without an explicit mode. */
#if defined(WCRT_DLL)
__declspec(dllimport) extern int _fmode;
#else
extern int _fmode;
#endif
/** @brief Sets the default byte translation for future opens. */
errno_t __cdecl _set_fmode(int mode);

double atof(const char *string);
int atoi(const char *string);
long atol(const char *string);
double strtod(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer);
long strtol(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer, int base);
unsigned long strtoul(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer, int base);
/** @brief Converts an int to a Microsoft radix string. */
char *_itoa(int value, char *buffer, int radix);
/** @brief Converts a long to a Microsoft radix string. */
char *_ltoa(long value, char *buffer, int radix);
/** @brief Converts an unsigned long to a Microsoft radix string. */
char *_ultoa(unsigned long value, char *buffer, int radix);
/** @brief Converts a signed 64-bit integer to a Microsoft radix string. */
char *_i64toa(wcrt_ms_int64 value, char *buffer, int radix);
/** @brief Converts an unsigned 64-bit integer to a Microsoft radix string. */
char *_ui64toa(wcrt_ms_uint64 value, char *buffer, int radix);
/** @brief Converts a decimal string to a Microsoft 64-bit integer. */
wcrt_ms_int64 _atoi64(const char *string);
/** @brief Parses a signed Microsoft 64-bit integer with a stopping pointer. */
wcrt_ms_int64 _strtoi64(const char *string, char **end_pointer, int base);
/** @brief Parses an unsigned Microsoft 64-bit integer. */
wcrt_ms_uint64 _strtoui64(const char *string, char **end_pointer, int base);
int rand(void);
void srand(unsigned int seed);
#if defined(_CRT_RAND_S)
/** @brief Fills an unsigned integer using the Windows system RNG. */
errno_t rand_s(unsigned int *random_value);
#endif
/** @brief Copies swapped byte pairs, leaving an odd trailing byte untouched. */
void __cdecl _swab(char *source, char *destination, int count);
void *calloc(size_t count, size_t size);
void free(void *memory);
void *malloc(size_t size);
void *realloc(void *memory, size_t size);
/** @brief Reports the size of a live allocation from WCRT's heap. */
size_t __cdecl _msize(void *memory);
void abort(void);
/** @brief Terminates the process for an invalid Microsoft CRT argument. */
void __cdecl _invoke_watson(const wchar_t *expression, const wchar_t *function,
    const wchar_t *file, unsigned int line, size_t reserved);
_invalid_parameter_handler __cdecl _set_invalid_parameter_handler(
    _invalid_parameter_handler handler);
_invalid_parameter_handler __cdecl _get_invalid_parameter_handler(void);
_invalid_parameter_handler __cdecl _set_thread_local_invalid_parameter_handler(
    _invalid_parameter_handler handler);
_invalid_parameter_handler __cdecl _get_thread_local_invalid_parameter_handler(
    void);
void __cdecl _invalid_parameter(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    size_t reserved);
void __cdecl _invalid_parameter_noinfo(void);
void __cdecl _invalid_parameter_noinfo_noreturn(void);
int atexit(void (*function)(void));
void exit(int status);
/** @brief Returns the address of the configured narrow argument count. */
int *__cdecl __p___argc(void);
/** @brief Returns the address of the configured narrow argument vector. */
char ***__cdecl __p___argv(void);
#if !defined(WCRT_C89) && \
    ((defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L) || \
     (defined(__cplusplus) && __cplusplus >= 201103L))
int at_quick_exit(void (__cdecl *function)(void));
void quick_exit(int status);
#endif
/** @brief Terminates immediately with the supplied process status. */
void __cdecl _exit(int status);
char *getenv(const char *name);
/** @brief Rotates a 32-bit value to the left. */
/* GCC's Windows intrinsics can define _rotl as a function-like macro. */
unsigned int __cdecl (_rotl)(unsigned int value, int count);
/** @brief Copies a process environment value into storage owned by the caller.
 */
errno_t __cdecl _dupenv_s(char **value, size_t *count, const char *name);
/** @brief Returns the address of the CRT's narrow environment vector. */
char ***__cdecl __p__environ(void);
/** @brief Initializes the CRT's narrow environment vector on first use. */
int __cdecl _initialize_narrow_environment(void);
/** @brief Returns the narrow environment vector captured at initialization. */
char **__cdecl _get_initial_narrow_environment(void);
#ifndef _environ
#define _environ (*__p__environ())
#endif
/** @brief Resolves a narrow path to an absolute Windows path. */
char *_fullpath(char *absolute, const char *relative, size_t size);
/** @brief Constructs a narrow path in a caller-sized buffer. */
void _makepath(char *path, const char *drive, const char *directory,
    const char *filename, const char *extension);
/** @brief Separates a narrow path into optional component buffers. */
void _splitpath(const char *path, char *drive, char *directory,
    char *filename, char *extension);
#if defined(WCRT_POSIX)
/** @brief Resolves an existing path to a selected absolute representation. */
char *realpath(const char *path, char *resolved);
#endif
int system(const char *command);
void *bsearch(const void *key, const void *base, size_t count, size_t size,
    int (*compare)(const void *, const void *));
void qsort(void *base, size_t count, size_t size,
    int (*compare)(const void *, const void *));
int abs(int value);
long labs(long value);
div_t div(int numerator, int denominator);
ldiv_t ldiv(long numerator, long denominator);
int mblen(const char *string, size_t count);
int mbtowc(wchar_t *WCRT_RESTRICT wide,
    const char *WCRT_RESTRICT string, size_t count);
int wctomb(char *string, wchar_t wide);
size_t mbstowcs(wchar_t *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source, size_t count);
size_t wcstombs(char *WCRT_RESTRICT destination,
    const wchar_t *WCRT_RESTRICT source, size_t count);

#if !defined(WCRT_C89) && \
    ((defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L) || \
     (defined(__cplusplus) && __cplusplus >= 201103L))
void _Exit(int status);
long long atoll(const char *string);
long long llabs(long long value);
lldiv_t lldiv(long long numerator, long long denominator);
float strtof(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer);
long double strtold(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer);
long long strtoll(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer, int base);
unsigned long long strtoull(const char *WCRT_RESTRICT string,
    char **WCRT_RESTRICT end_pointer, int base);
#endif

#ifdef __cplusplus
}
#endif

#endif
