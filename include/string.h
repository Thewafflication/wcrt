/**
 * @file string.h
 * @brief Declares C89 byte and string handling facilities.
 */

#ifndef WCRT_STRING_H
#define WCRT_STRING_H

#include <stddef.h>
#include <errno.h>
#include <wcrt/restrict.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Microsoft secure-CRT object-size type. */
typedef size_t rsize_t;

/** @brief Requests truncation with guaranteed termination. */
#ifndef _TRUNCATE
#define _TRUNCATE ((rsize_t)-1)
#endif

/** @brief Reports successful truncation by a secure string function. */
#ifndef STRUNCATE
#define STRUNCATE 80
#endif

/** @brief Return value for invalid Microsoft comparison parameters. */
#define _NLSCMPERROR 2147483647

/** @brief Compares UTF-16 strings after C-locale lowercase mapping. */
int __cdecl _wcsicmp(const wchar_t *left, const wchar_t *right);
/** @brief Compares at most count UTF-16 code units after lowercase mapping. */
int __cdecl _wcsnicmp(const wchar_t *left, const wchar_t *right, size_t count);
/** @brief Counts UTF-16 code units without reading past capacity. */
size_t __cdecl wcsnlen(const wchar_t *source, size_t capacity);
/** @brief Copies a bounded UTF-16 prefix and appends a terminator. */
errno_t __cdecl wcsncpy_s(wchar_t *destination, size_t capacity,
    const wchar_t *source, size_t count);
/** @brief Copies a complete UTF-16 string into a bounded destination. */
errno_t __cdecl wcscpy_s(
    wchar_t *destination, size_t capacity, const wchar_t *source);

void *memcpy(void *WCRT_RESTRICT destination,
    const void *WCRT_RESTRICT source, size_t count);
void *memmove(void *destination, const void *source, size_t count);
/** @brief Copies through a sentinel byte within the bounded count. */
void *_memccpy(void *destination, const void *source, int sentinel,
    size_t count);
char *strcpy(char *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source);
char *strncpy(char *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source, size_t count);
char *strcat(char *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source);
char *strncat(char *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source, size_t count);
int memcmp(const void *left, const void *right, size_t count);
int strcmp(const char *left, const char *right);
int strcoll(const char *left, const char *right);
int strncmp(const char *left, const char *right, size_t count);
size_t strxfrm(char *WCRT_RESTRICT destination,
    const char *WCRT_RESTRICT source, size_t count);
void *memchr(const void *memory, int character, size_t count);
char *strchr(const char *string, int character);
size_t strcspn(const char *string, const char *reject);
char *strpbrk(const char *string, const char *accept);
char *strrchr(const char *string, int character);
size_t strspn(const char *string, const char *accept);
char *strstr(const char *haystack, const char *needle);
char *strtok(char *WCRT_RESTRICT string,
    const char *WCRT_RESTRICT delimiters);
void *memset(void *memory, int character, size_t count);
char *strerror(int error_number);
size_t strlen(const char *string);
/** @brief Compares two strings without regard to case. */
int _stricmp(const char *left, const char *right);
/** @brief Compares bounded strings without regard to case. */
int _strnicmp(const char *left, const char *right, size_t count);
/** @brief Compares memory without regard to byte case. */
int _memicmp(const void *left, const void *right, size_t count);
/** @brief Converts a string to lowercase in place. */
char *_strlwr(char *string);
/** @brief Converts a string to uppercase in place. */
char *_strupr(char *string);
/** @brief Reverses a string in place. */
char *_strrev(char *string);
/** @brief Allocates a duplicate of a string. */
char *_strdup(const char *string);
#if defined(WCRT_POSIX)
/** @brief Allocates a POSIX duplicate of a string. */
char *strdup(const char *string);
/** @brief Allocates a bounded POSIX duplicate of a string. */
char *strndup(const char *string, size_t count);
#endif
/** @brief Sets every character in a string. */
char *_strset(char *string, int character);
/** @brief Sets a bounded number of characters in a string. */
char *_strnset(char *string, int character, size_t count);
/** @brief Copies a string under the Microsoft secure-CRT contract. */
errno_t strcpy_s(char *destination, rsize_t destination_size,
    const char *source);
/** @brief Copies a bounded string under the secure-CRT contract. */
errno_t strncpy_s(char *destination, rsize_t destination_size,
    const char *source, rsize_t count);
/** @brief Appends a string under the Microsoft secure-CRT contract. */
errno_t strcat_s(char *destination, rsize_t destination_size,
    const char *source);

#ifdef __cplusplus
}

extern "C++" {
template <size_t Capacity>
inline errno_t wcscpy_s(wchar_t (&destination)[Capacity], const wchar_t *source)
{
    return wcscpy_s(destination, Capacity, source);
}

template <size_t Capacity>
inline errno_t wcsncpy_s(
    wchar_t (&destination)[Capacity], const wchar_t *source, size_t count)
{
    return wcsncpy_s(destination, Capacity, source, count);
}
}
#endif

#endif
