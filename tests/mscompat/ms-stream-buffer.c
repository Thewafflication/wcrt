/**
 * @file ms-stream-buffer.c
 * @brief Checks the Microsoft filebuf fields.
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int invalid_calls;

static void __cdecl count_invalid(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    uintptr_t reserved)
{
    (void)expression;
    (void)function;
    (void)file;
    (void)line;
    (void)reserved;
    ++invalid_calls;
}

int main(void)
{
    FILE *stream;
    FILE *other;
    char **base = NULL;
    char **position = NULL;
    int *available = NULL;
    char **other_base = NULL;
    char **other_position = NULL;
    int *other_available = NULL;
    char path[L_tmpnam];
    _invalid_parameter_handler previous;

    if (tmpnam(path) == NULL) return 1;
    stream = fopen(path, "wb");
    other = fopen("NUL", "rb");
    if (stream == NULL || other == NULL) return 2;
    if (_get_stream_buffer_pointers(stream, &base, &position, &available) ||
        base == NULL || position == NULL || available == NULL ||
        base == position || *base != NULL || *position != NULL ||
        *available != 0)
        return 3;
    if (_get_stream_buffer_pointers(other, &other_base, NULL, NULL) ||
        _get_stream_buffer_pointers(other, NULL, &other_position, NULL) ||
        _get_stream_buffer_pointers(other, NULL, NULL, &other_available) ||
        _get_stream_buffer_pointers(other, NULL, NULL, NULL) ||
        other_base == base || other_position == position ||
        other_available == available)
        return 4;

    if (fputc('q', stream) != 'q' || fflush(stream) != 0 ||
        freopen(path, "rb", stream) != stream || fgetc(stream) != 'q' ||
        fgetc(stream) != EOF || *base != NULL || *position != NULL ||
        *available != 0)
        return 5;
    other_base = NULL;
    other_position = NULL;
    other_available = NULL;
    if (_get_stream_buffer_pointers(
            stream, &other_base, &other_position, &other_available) ||
        other_base != base || other_position != position ||
        other_available != available)
        return 6;
    if (fclose(stream) || fclose(other) || remove(path)) return 7;

    previous = _set_invalid_parameter_handler(count_invalid);
    errno = 0;
    if (_get_stream_buffer_pointers(
            NULL, &other_base, &other_position, &other_available) != EINVAL ||
        errno != EINVAL || invalid_calls != 1 || other_base != base ||
        other_position != position || other_available != available)
        return 8;
    _set_invalid_parameter_handler(previous);
    return 0;
}
