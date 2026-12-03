/** @file ms_path.h @brief Declares the bounded Microsoft wide path helpers. */

#ifndef WCRT_MS_PATH_H
#define WCRT_MS_PATH_H

#include <errno.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

errno_t __cdecl _wmakepath_s(wchar_t *path, size_t capacity,
    const wchar_t *drive, const wchar_t *directory, const wchar_t *filename,
    const wchar_t *extension);
errno_t __cdecl _wsplitpath_s(const wchar_t *path, wchar_t *drive,
    size_t drive_capacity, wchar_t *directory, size_t directory_capacity,
    wchar_t *filename, size_t filename_capacity, wchar_t *extension,
    size_t extension_capacity);

#ifdef __cplusplus
}

template <size_t capacity>
inline errno_t _wmakepath_s(wchar_t (&path)[capacity], const wchar_t *drive,
    const wchar_t *directory, const wchar_t *filename, const wchar_t *extension)
{
    return _wmakepath_s(path, capacity, drive, directory, filename, extension);
}

template <size_t drive_size, size_t dir_size, size_t name_size, size_t ext_size>
inline errno_t _wsplitpath_s(const wchar_t *path, wchar_t (&drive)[drive_size],
    wchar_t (&directory)[dir_size], wchar_t (&filename)[name_size],
    wchar_t (&extension)[ext_size])
{
    return _wsplitpath_s(path, drive, drive_size, directory, dir_size,
        filename, name_size, extension, ext_size);
}
#endif

#endif
