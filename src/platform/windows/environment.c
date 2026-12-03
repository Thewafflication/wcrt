/** @file environment.c @brief Provides the Microsoft narrow environment vector.
 */

#define WCRT_POSIX 1

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "../../internal/lock.h"

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

#define WCRT_CP_ACP 0U

__declspec(dllimport) wchar_t *WCRT_WINAPI GetEnvironmentStringsW(void);
__declspec(dllimport) int WCRT_WINAPI FreeEnvironmentStringsW(wchar_t *block);
__declspec(dllimport) int WCRT_WINAPI WideCharToMultiByte(
    unsigned int code_page, unsigned long flags, const wchar_t *wide,
    int wide_count, char *narrow, int capacity, const char *replacement,
    int *used_replacement);

static struct wcrt_lock wcrt_environment_lock;
static char **wcrt_initial_environment;
static char **wcrt_environment;

/** @brief Converts an owned UTF-16 environment block to an ACP pointer vector.
 */
static int wcrt_capture_environment(wchar_t *block, char ***result)
{
    const wchar_t *cursor = block;
    size_t count = 0;
    int wide_count;
    int bytes;
    char **entries;
    char *text;
    size_t index = 0;

    while (*cursor != L'\0') {
        /* Windows per-drive current directories start with '='. */
        if (*cursor != L'=') ++count;
        while (*cursor++ != L'\0') { }
    }
    if (cursor - block >= INT_MAX) return ENOMEM;
    wide_count = (int)(cursor - block) + 1;
    bytes = WideCharToMultiByte(
        WCRT_CP_ACP, 0, block, wide_count, NULL, 0, NULL, NULL);
    if (bytes <= 0) return EIO;
    if (count + 1 > ((size_t)-1 - (size_t)bytes) / sizeof(*entries))
        return ENOMEM;
    entries = (char **)malloc((count + 1) * sizeof(*entries) + (size_t)bytes);
    if (entries == NULL) return ENOMEM;
    text = (char *)(entries + count + 1);
    if (!WideCharToMultiByte(
            WCRT_CP_ACP, 0, block, wide_count, text, bytes, NULL, NULL)) {
        free(entries);
        return EIO;
    }
    cursor = block;
    while (*cursor != L'\0') {
        if (*cursor != L'=') entries[index++] = text;
        while (*cursor++ != L'\0') { }
        text += strlen(text) + 1;
    }
    entries[index] = NULL;
    *result = entries;
    return 0;
}

int __cdecl _initialize_narrow_environment(void)
{
    int error = 0;
    wchar_t *block;
    if (__wcrt_lock_acquire(&wcrt_environment_lock) != 0) {
        errno = EIO;
        return -1;
    }
    if (wcrt_initial_environment == NULL) {
        block = GetEnvironmentStringsW();
        if (block == NULL) {
            error = EIO;
        } else {
            error = wcrt_capture_environment(block, &wcrt_initial_environment);
            FreeEnvironmentStringsW(block);
        }
        if (error == 0) wcrt_environment = wcrt_initial_environment;
    }
    __wcrt_lock_release(&wcrt_environment_lock);
    if (error == 0) return 0;
    errno = error;
    return -1;
}

char ***__cdecl __p__environ(void)
{
    _initialize_narrow_environment();
    return &wcrt_environment;
}

char **__cdecl _get_initial_narrow_environment(void)
{
    if (_initialize_narrow_environment() != 0) return NULL;
    return wcrt_initial_environment;
}
