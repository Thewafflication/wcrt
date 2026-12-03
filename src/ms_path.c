/**
 * @file ms_path.c
 * @brief Implements lexical Microsoft path construction and splitting.
 */

#include <errno.h>
#include <stdlib.h>
#include <string.h>

static int wcrt_path_separator(wchar_t character)
{
    return character == L'/' || character == L'\\';
}

/** @brief Copies one component range when its output is requested. */
static void wcrt_path_component(char *output, const char *start, size_t size)
{
    if (output != NULL) {
        memcpy(output, start, size);
        output[size] = '\0';
    }
}

void _makepath(char *path, const char *drive, const char *directory,
    const char *filename, const char *extension)
{
    char *cursor = path;
    const char *start;

    if (path == NULL) {
        errno = EINVAL;
        return;
    }
    if (drive != NULL && *drive != '\0') {
        *cursor++ = *drive;
        *cursor++ = ':';
    }
    if (directory != NULL && *directory != '\0') {
        start = directory;
        while (*directory != '\0') *cursor++ = *directory++;
        if (directory > start && !wcrt_path_separator(directory[-1]))
            *cursor++ = '\\';
    }
    if (filename != NULL) {
        while (*filename != '\0') *cursor++ = *filename++;
    }
    if (extension != NULL && *extension != '\0') {
        if (*extension != '.') *cursor++ = '.';
        while (*extension != '\0') *cursor++ = *extension++;
    }
    *cursor = '\0';
}

void _splitpath(const char *path, char *drive, char *directory,
    char *filename, char *extension)
{
    const char *start;
    const char *basename;
    const char *dot = NULL;
    const char *cursor;

    if (path == NULL) {
        if (drive != NULL) *drive = '\0';
        if (directory != NULL) *directory = '\0';
        if (filename != NULL) *filename = '\0';
        if (extension != NULL) *extension = '\0';
        errno = EINVAL;
        return;
    }
    start = path;
    if (path[0] != '\0' && path[1] == ':') start += 2;
    wcrt_path_component(drive, path, (size_t)(start - path));
    basename = start;
    for (cursor = start; *cursor != '\0'; ++cursor) {
        if (wcrt_path_separator(*cursor)) {
            basename = cursor + 1;
            dot = NULL;
        } else if (*cursor == '.') {
            dot = cursor;
        }
    }
    wcrt_path_component(directory, start, (size_t)(basename - start));
    if (dot == NULL) dot = cursor;
    wcrt_path_component(filename, basename, (size_t)(dot - basename));
    wcrt_path_component(extension, dot, (size_t)(cursor - dot));
}

/* Paste one span, reserving space for the final terminator. */
static int wcrt_append_path_span(wchar_t **cursor, size_t *remaining,
    const wchar_t *text, size_t length)
{
    if (length > *remaining) return 0;
    if (length != 0) {
        memcpy(*cursor, text, length * sizeof(wchar_t));
        *cursor += length;
        *remaining -= length;
    }
    return 1;
}

static size_t wcrt_wide_path_length(const wchar_t *text, size_t limit)
{
    size_t length = 0;
    if (text != NULL) {
        while (length < limit && text[length] != L'\0') ++length;
    }
    return length;
}

errno_t __cdecl _wmakepath_s(wchar_t *path, size_t capacity,
    const wchar_t *drive, const wchar_t *directory, const wchar_t *filename,
    const wchar_t *extension)
{
    wchar_t volume[2];
    wchar_t *cursor = path;
    size_t remaining;
    size_t length;

    if (path == NULL || capacity == 0) {
        errno = EINVAL;
        return EINVAL;
    }
    remaining = capacity - 1;
    if (drive != NULL && *drive != L'\0') {
        volume[0] = *drive;
        volume[1] = L':';
        if (!wcrt_append_path_span(&cursor, &remaining, volume, 2))
            goto too_short;
    }
    length = wcrt_wide_path_length(directory, remaining + 1);
    if (!wcrt_append_path_span(&cursor, &remaining, directory, length))
        goto too_short;
    if (length != 0 && !wcrt_path_separator(directory[length - 1]) &&
        !wcrt_append_path_span(&cursor, &remaining, L"\\", 1)) goto too_short;
    length = wcrt_wide_path_length(filename, remaining + 1);
    if (!wcrt_append_path_span(&cursor, &remaining, filename, length))
        goto too_short;
    if (extension != NULL && *extension != L'\0') {
        if (*extension != L'.' &&
            !wcrt_append_path_span(&cursor, &remaining, L".", 1))
            goto too_short;
        length = wcrt_wide_path_length(extension, remaining + 1);
        if (!wcrt_append_path_span(&cursor, &remaining, extension, length))
            goto too_short;
    }
    *cursor = L'\0';
    return 0;

too_short:
    *path = L'\0';
    errno = ERANGE;
    return ERANGE;
}

errno_t __cdecl _wsplitpath_s(const wchar_t *path, wchar_t *drive,
    size_t drive_capacity, wchar_t *directory, size_t directory_capacity,
    wchar_t *filename, size_t filename_capacity, wchar_t *extension,
    size_t extension_capacity)
{
    wchar_t *outputs[] = {drive, directory, filename, extension};
    size_t capacities[] = {drive_capacity, directory_capacity,
        filename_capacity, extension_capacity};
    const wchar_t *boundaries[5];
    const wchar_t *cursor;
    size_t index;
    size_t length;
    errno_t error = EINVAL;

    for (index = 0; index < 4; ++index) {
        if ((outputs[index] == NULL) != (capacities[index] == 0)) goto failure;
    }
    if (path == NULL) goto failure;

    boundaries[0] = path;
    if (*path != L'\0' && path[1] == L':') path += 2;
    boundaries[1] = path;
    boundaries[2] = path;
    boundaries[3] = NULL;
    for (cursor = path; *cursor != L'\0'; ++cursor) {
        if (wcrt_path_separator(*cursor)) {
            boundaries[2] = cursor + 1;
            boundaries[3] = NULL;
        } else if (*cursor == L'.') {
            boundaries[3] = cursor;
        }
    }
    if (boundaries[3] == NULL) boundaries[3] = cursor;
    boundaries[4] = cursor;

    for (index = 0; index < 4; ++index) {
        if (outputs[index] == NULL) continue;
        length = (size_t)(boundaries[index + 1] - boundaries[index]);
        if (length >= capacities[index]) {
            error = ERANGE;
            goto failure;
        }
        memcpy(outputs[index], boundaries[index], length * sizeof(wchar_t));
        outputs[index][length] = L'\0';
    }
    return 0;

failure:
    for (index = 0; index < 4; ++index) {
        if (outputs[index] != NULL && capacities[index] != 0)
            *outputs[index] = L'\0';
    }
    errno = error;
    return error;
}
