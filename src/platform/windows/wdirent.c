/** @file wdirent.c @brief UTF-16 directory enumeration for GNU archives. */
#define WCRT_POSIX 1
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <wcrt/gnu_crt.h>
#include <windows.h>

struct wcrt_wdirectory {
    HANDLE handle;
    int pending;
    WIN32_FIND_DATAW data;
    struct _wdirent entry;
};

static size_t wcrt_wdirent_length(const wchar_t *text)
{
    const wchar_t *end = text;
    while (*end != L'\0') ++end;
    return (size_t)(end - text);
}

static void wcrt_wdirent_error(unsigned long error)
{
    switch (error) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_NAME: errno = ENOENT; break;
        case ERROR_ACCESS_DENIED: errno = EACCES; break;
        case ERROR_NOT_ENOUGH_MEMORY: errno = ENOMEM; break;
        case ERROR_TOO_MANY_OPEN_FILES: errno = EMFILE; break;
        default: errno = EIO; break;
    }
}

_WDIR *__cdecl _wopendir(const wchar_t *path)
{
    DWORD attributes;
    DWORD error;
    _WDIR *directory;
    wchar_t *pattern;
    size_t length;
    int separator;

    if (path == NULL || *path == L'\0') {
        errno = ENOENT;
        return NULL;
    }
    attributes = GetFileAttributesW(path);
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        wcrt_wdirent_error(GetLastError());
        return NULL;
    }
    if (!(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        errno = ENOTDIR;
        return NULL;
    }
    length = wcrt_wdirent_length(path);
    separator = path[length - 1] != L'/' && path[length - 1] != L'\\' &&
        !(length == 2 && path[1] == L':');
    if (length > (size_t)-1 / sizeof(wchar_t) - 3) {
        errno = ERANGE;
        return NULL;
    }
    directory = (_WDIR *)malloc(sizeof(*directory));
    if (directory == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    pattern = (wchar_t *)malloc((length + 2 + separator) * sizeof(*pattern));
    if (pattern == NULL) {
        free(directory);
        errno = ENOMEM;
        return NULL;
    }
    memcpy(pattern, path, length * sizeof(*pattern));
    if (separator) pattern[length++] = L'\\';
    pattern[length++] = L'*';
    pattern[length] = L'\0';
    directory->handle = FindFirstFileW(pattern, &directory->data);
    error = directory->handle == INVALID_HANDLE_VALUE ? GetLastError() : 0;
    free(pattern);
    if (directory->handle == INVALID_HANDLE_VALUE &&
        error != ERROR_FILE_NOT_FOUND && error != ERROR_NO_MORE_FILES) {
        free(directory);
        wcrt_wdirent_error(error);
        return NULL;
    }
    directory->pending = directory->handle != INVALID_HANDLE_VALUE;
    return directory;
}

struct _wdirent *__cdecl _wreaddir(_WDIR *directory)
{
    unsigned long error;
    size_t length;
    if (directory == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (directory->handle == INVALID_HANDLE_VALUE) return NULL;
    if (directory->pending) {
        directory->pending = 0;
    } else if (!FindNextFileW(directory->handle, &directory->data)) {
        error = GetLastError();
        if (error != ERROR_NO_MORE_FILES) wcrt_wdirent_error(error);
        return NULL;
    }
    length = wcrt_wdirent_length(directory->data.cFileName);
    directory->entry.d_ino = 0;
    directory->entry.d_reclen = 0;
    directory->entry.d_namlen = (unsigned short)length;
    memcpy(directory->entry.d_name, directory->data.cFileName,
        (length + 1) * sizeof(wchar_t));
    return &directory->entry;
}

int __cdecl _wclosedir(_WDIR *directory)
{
    unsigned long error = 0;
    if (directory == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (directory->handle != INVALID_HANDLE_VALUE &&
        !FindClose(directory->handle)) error = GetLastError();
    free(directory);
    if (error != 0) {
        wcrt_wdirent_error(error);
        return -1;
    }
    return 0;
}
