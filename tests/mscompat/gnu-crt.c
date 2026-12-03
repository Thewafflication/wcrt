/** @file gnu-crt.c @brief Verifies selected GNU archive C runtime entry points.
 */
#include <string.h>
#include <errno.h>
#include <locale.h>
#include <sys/stat.h>
#include <wcrt/gnu_crt.h>

static int format(char *output, size_t count, const char *pattern, ...)
{
    va_list arguments;
    int result;
    va_start(arguments, pattern);
    result = __ms_vsnprintf(output, count, pattern, arguments);
    va_end(arguments);
    return result;
}

int main(int count, char **arguments)
{
    char recorded[5] = { 'x', 'x', 'x', 'x', '!' };
    const char bytes[] = { 'x', 'y' };
    const wchar_t wide[] = { 0xd83d, 0xde80 };
    const wcrt_ms_int64 far = ((wcrt_ms_int64)1 << 33) + 123;
    FILE *stream;
    struct _stat64 metadata;
    int descriptor;
    int result = 0;
    if (count > 1 && arguments[1][0] == 'f') {
        _assert("gnu archive", "gnu-crt.c", 4294967295U);
        return 90;
    }
    if (__acrt_iob_func(0) != stdin || __acrt_iob_func(1) != stdout ||
        __acrt_iob_func(2) != stderr || __acrt_iob_func(3) != NULL) return 1;
    if (format(NULL, 0, "%I64d", 9876543210LL) != 10) return 2;
    if (format(recorded, 4, "%s", "abcdef") != 6 ||
        strcmp(recorded, "abc") != 0 || recorded[4] != '!') return 3;
    if (format(recorded, 4, "%s", "abc") != 3 ||
        strcmp(recorded, "abc") != 0 || recorded[4] != '!') return 4;
    if (setlocale(LC_ALL, "C") == NULL || ___mb_cur_max_func() != 1) return 5;
    if (strnlen(bytes, 2) != 2 || strnlen(bytes, 0) != 0 ||
        strnlen("short", 9) != 5 || wcsnlen(wide, 2) != 2 ||
        wcsnlen(wide, 0) != 0 || wcsnlen(L"short", 9) != 5) return 14;
    errno = 0;
    if (fseeko64(NULL, 0, SEEK_SET) != -1 || errno != EINVAL ||
        ftello64(NULL) != -1 || errno != EINVAL) return 6;
    stream = tmpfile();
    if (stream == NULL) return 7;
    if (fgetc(stream) != EOF || !feof(stream) ||
        fseeko64(stream, far, SEEK_SET) != 0 || feof(stream) ||
        ftello64(stream) != far || ftell(stream) != -1L) result = 8;
    if (_fseeki64(stream, -23, SEEK_CUR) != 0 ||
        _ftelli64(stream) != far - 23 || _fseeki64(stream, 0, SEEK_END) != 0 ||
        ftello64(stream) != 0) result = 9;
    descriptor = _fileno(stream);
    if (descriptor < 0 || lseek64(descriptor, far, SEEK_SET) != far ||
        ftruncate64(descriptor, 3) != 0 || ftello64(stream) != far ||
        fstat64(descriptor, &metadata) != 0 || metadata.st_size != 3)
        result = 11;
    if (ftruncate64(descriptor, -4294967289LL) != -1 || errno != EINVAL ||
        fstat64(descriptor, &metadata) != 0 || metadata.st_size != 3)
        result = 12;
    if (lseek64(descriptor, 0, SEEK_SET) != 0 || fgetc(stream) != 0 ||
        fgetc(stream) != 0 || fgetc(stream) != 0 || fgetc(stream) != EOF)
        result = 13;
    if (fclose(stream) != 0) result = 10;
    return result;
}
