/**
 * @file wchar_io.c
 * @brief Implements stream orientation and unformatted wide I/O.
 */

#include <errno.h>
#include <wchar.h>

#include "internal/file.h"

int fwide(FILE *stream, int mode)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return 0;
    result = __wcrt_orient_stream(stream, mode);
    __wcrt_unlock_stream(stream);
    return result;
}

static wint_t wcrt_read_wide_byte(FILE *stream)
{
    unsigned char byte;
    size_t transferred;

    if (__wcrt_file_read(stream, &byte, 1, &transferred) != 0) {
        stream->error = 1;
        return WEOF;
    }
    if (transferred == 0) {
        stream->end_of_file = 1;
        return WEOF;
    }
    return (wint_t)byte;
}

static wint_t wcrt_fgetwc_unlocked(FILE *stream)
{
    wint_t character;

    if (stream == (FILE *)0) return WEOF;
    __wcrt_prepare_stream(stream);
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_WIDE) != 0) {
        return WEOF;
    }
    if (!(stream->flags & WCRT_FILE_READ)) {
        stream->error = 1;
        return WEOF;
    }
    if (stream->has_wide_pushback) {
        character = stream->wide_pushback;
        stream->has_wide_pushback = 0;
        stream->wide_pushback = WEOF;
        return character;
    }
    character = wcrt_read_wide_byte(stream);
    if (!(stream->flags & WCRT_FILE_BINARY) && character == (wint_t)'\r') {
        wint_t next = wcrt_read_wide_byte(stream);
        if (next == (wint_t)'\n') return (wint_t)'\n';
        if (next != WEOF) {
            stream->wide_pushback = next;
            stream->has_wide_pushback = 1;
        } else if (!stream->error) {
            stream->end_of_file = 0;
        }
    }
    return character;
}

wint_t fgetwc(FILE *stream)
{
    wint_t result;
    if (__wcrt_lock_stream(stream) != 0) return WEOF;
    result = wcrt_fgetwc_unlocked(stream);
    __wcrt_unlock_stream(stream);
    return result;
}

wint_t getwc(FILE *stream)
{
    return fgetwc(stream);
}

wint_t getwchar(void)
{
    return fgetwc(stdin);
}

static wint_t wcrt_fputwc_unlocked(wchar_t character, FILE *stream)
{
    unsigned char byte;
    size_t transferred;

    if (stream == (FILE *)0) return WEOF;
    __wcrt_prepare_stream(stream);
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_WIDE) != 0) {
        return WEOF;
    }
    if (!(stream->flags & WCRT_FILE_WRITE)) {
        stream->error = 1;
        return WEOF;
    }
    if ((wint_t)character > 0xffU) {
        stream->error = 1;
        errno = EILSEQ;
        return WEOF;
    }
    byte = (unsigned char)character;
    if (!(stream->flags & WCRT_FILE_BINARY) && byte == '\n') {
        unsigned char carriage_return = '\r';
        if (__wcrt_file_write(stream, &carriage_return, 1, &transferred) != 0 ||
            transferred != 1) {
            stream->error = 1;
            return WEOF;
        }
    }
    if (__wcrt_file_write(stream, &byte, 1, &transferred) != 0 ||
        transferred != 1) {
        stream->error = 1;
        return WEOF;
    }
    return (wint_t)character;
}

wint_t fputwc(wchar_t character, FILE *stream)
{
    wint_t result;
    if (__wcrt_lock_stream(stream) != 0) return WEOF;
    result = wcrt_fputwc_unlocked(character, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

wint_t putwc(wchar_t character, FILE *stream)
{
    return fputwc(character, stream);
}

wint_t putwchar(wchar_t character)
{
    return fputwc(character, stdout);
}

static wchar_t *wcrt_fgetws_unlocked(
    wchar_t *destination, int capacity, FILE *stream)
{
    int length = 0;
    wint_t character = WEOF;

    if (destination == (wchar_t *)0 || stream == (FILE *)0 || capacity <= 0) {
        return (wchar_t *)0;
    }
    while (length + 1 < capacity) {
        character = wcrt_fgetwc_unlocked(stream);
        if (character == WEOF) break;
        destination[length++] = (wchar_t)character;
        if (character == (wint_t)'\n') break;
    }
    if (length == 0 && capacity > 1 && character == WEOF) {
        return (wchar_t *)0;
    }
    destination[length] = 0;
    return destination;
}

wchar_t *fgetws(wchar_t *destination, int capacity, FILE *stream)
{
    wchar_t *result;
    if (__wcrt_lock_stream(stream) != 0) return NULL;
    result = wcrt_fgetws_unlocked(destination, capacity, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static int wcrt_fputws_unlocked(const wchar_t *string, FILE *stream)
{
    while (*string != 0) {
        if (wcrt_fputwc_unlocked(*string++, stream) == WEOF) return -1;
    }
    return 0;
}

int fputws(const wchar_t *string, FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_fputws_unlocked(string, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static wint_t wcrt_ungetwc_unlocked(wint_t character, FILE *stream)
{
    if (stream == (FILE *)0 || character == WEOF) return WEOF;
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_WIDE) != 0) {
        return WEOF;
    }
    if (character > 0xffU) {
        stream->error = 1;
        errno = EILSEQ;
        return WEOF;
    }
    if (stream->has_wide_pushback) return WEOF;
    stream->wide_pushback = character;
    stream->has_wide_pushback = 1;
    stream->end_of_file = 0;
    return character;
}

wint_t ungetwc(wint_t character, FILE *stream)
{
    wint_t result;
    if (__wcrt_lock_stream(stream) != 0) return WEOF;
    result = wcrt_ungetwc_unlocked(character, stream);
    __wcrt_unlock_stream(stream);
    return result;
}
