/** @file ms-stdio.c @brief Checks the WFC Microsoft formatted output imports.
 */

#include <errno.h>
#include <fenv.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wcrt/ms_stdio.h>

#define LEGACY_NULL 1ULL
#define STANDARD_COUNT 2ULL
#define LEGACY_WIDE 4ULL
#define LEGACY_MS 8ULL
#define THREE_DIGIT_EXPONENT 16ULL
#define STANDARD_ROUNDING 32ULL

struct counted_string {
    unsigned short length;
    unsigned short maximum_length;
    const void *buffer;
};

static int bad_parameters;

static void __cdecl check_bad_parameter(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    size_t reserved)
{
    if (!expression && !function && !file && line == 0 && reserved == 0) {
        ++bad_parameters;
    }
}

static int format_narrow(int secure, wcrt_ms_uint64 flags, char *buffer,
    size_t capacity, const char *format, ...)
{
    va_list args;
    int result;
    va_start(args, format);
    result = secure ? __stdio_common_vsprintf_s(
                          flags, buffer, capacity, format, NULL, args)
                    : __stdio_common_vsprintf(
                          flags, buffer, capacity, format, NULL, args);
    va_end(args);
    return result;
}

static int format_wide(wcrt_ms_uint64 flags, wchar_t *buffer,
    size_t capacity, const wchar_t *format, ...)
{
    va_list args;
    int result;
    va_start(args, format);
    result =
        __stdio_common_vswprintf(flags, buffer, capacity, format, NULL, args);
    va_end(args);
    return result;
}

static int format_stream(FILE *stream, const char *format, ...)
{
    va_list args;
    int result;
    va_start(args, format);
    result =
        __stdio_common_vfprintf(STANDARD_ROUNDING, stream, format, NULL, args);
    va_end(args);
    return result;
}

static int check_buffers(void)
{
    char buffer[8];
    wchar_t wide[8];
    memset(buffer, 'G', sizeof(buffer));
    if (format_narrow(0, 0, buffer, 3, "abc") != -2 ||
        memcmp(buffer, "ab\0G", 4) != 0) return 1;
    if (format_narrow(0, LEGACY_NULL, buffer, 3, "abc") != 3 ||
        memcmp(buffer, "abcG", 4) != 0) return 2;
    if (format_narrow(0, STANDARD_COUNT, buffer, 3, "abcde") != 5 ||
        memcmp(buffer, "ab\0G", 4) != 0) return 3;
    if (format_narrow(0, STANDARD_COUNT | LEGACY_NULL, buffer, 3, "abcde") !=
            -1 ||
        memcmp(buffer, "abcG", 4) != 0)
        return 4;
    if (format_narrow(0, 0, NULL, 0, "%s", "abcde") != 5 ||
        format_narrow(0, LEGACY_NULL, buffer, 0, "") != 0) return 5;

    wmemset(wide, L'G', 8);
    if (format_wide(0, wide, 3, L"abc") != -2 ||
        wmemcmp(wide, L"ab\0G", 4) != 0) return 6;
    if (format_wide(LEGACY_NULL, wide, 3, L"abc") != 3 ||
        wmemcmp(wide, L"abcG", 4) != 0) return 7;
    if (format_wide(STANDARD_COUNT, wide, 3, L"abcde") != 5 ||
        wmemcmp(wide, L"ab\0G", 4) != 0 ||
        format_wide(0, NULL, 0, L"%ls", L"abcde") != 5) return 8;
    return 0;
}

static int check_validation(void)
{
    char buffer[16] = {0};
    int stored = 17;
    if (_set_invalid_parameter_handler(check_bad_parameter) != NULL) return 10;
    if (format_narrow(1, 0, buffer, 3, "abc") != -1 ||
        buffer[0] != '\0' || errno != ERANGE || bad_parameters != 1) return 11;
    if (format_narrow(1, 0, buffer, sizeof(buffer), "%q", 1) != -1 ||
        buffer[0] != '\0' || errno != EINVAL || bad_parameters != 2) return 12;
    if (_get_printf_count_output() != 0 ||
        format_narrow(0, 0, buffer, sizeof(buffer), "a%nb", &stored) != -1 ||
        stored != 17 || bad_parameters != 3 || strcmp(buffer, "a") != 0)
        return 13;
    if (_set_printf_count_output(1) != 0 || _get_printf_count_output() != 1 ||
        format_narrow(0, 0, buffer, sizeof(buffer), "a%nb", &stored) != 2 ||
        stored != 1 || strcmp(buffer, "ab") != 0) return 14;
    if (format_narrow(1, 0, buffer, sizeof(buffer), "aa%nb", &stored) != -1 ||
        stored != 1 || buffer[0] != '\0' || bad_parameters != 4) return 15;
    if (format_narrow(1, 0, buffer, sizeof(buffer), "%s", (char *)NULL) != 6 ||
        strcmp(buffer, "(null)") != 0) return 16;
    if (_set_printf_count_output(0) != 1 ||
        _set_invalid_parameter_handler(NULL) != check_bad_parameter) return 17;
    return 0;
}

static int check_formats(void)
{
    char buffer[72];
    wchar_t wide[72];
    union { unsigned long long bits; double value; } infinity;
    const struct counted_string ansi = {3, 4, "abc"};
    const struct counted_string unicode = {6, 8, L"XYZ"};
    infinity.bits = 0x7ff0000000000000ULL;
    if (format_narrow(0, 0, buffer, sizeof(buffer), "%hZ/%.2wZ/%I64d",
        &ansi, &unicode, (wcrt_ms_int64)-47) != 11 ||
        strcmp(buffer, "abc/XYZ/-47") != 0) return 20;
    if (format_wide(0, wide, 72, L"%s %S %Z", "n", L"w", &unicode) != 7 ||
        wcscmp(wide, L"n w XYZ") != 0) return 21;
    if (format_wide(LEGACY_WIDE, wide, 72, L"%s %S %Z", L"w", "n", &ansi) !=
            7 ||
        wcscmp(wide, L"w n abc") != 0)
        return 22;
    if (format_narrow(0, LEGACY_MS | THREE_DIGIT_EXPONENT, buffer,
        sizeof(buffer), "%.3e", infinity.value) != 10 ||
        strcmp(buffer, "1.#IOe+000") != 0) return 23;
    if (format_narrow(0, 0, buffer, sizeof(buffer), "%.0f", 2.5) != 1 ||
        strcmp(buffer, "3") != 0) return 24;
    if (fesetround(FE_TONEAREST) != 0 ||
        format_wide(STANDARD_ROUNDING, wide, 72, L"%.0f %.0a", 2.5, 1.5) != 8 ||
        wcscmp(wide, L"2 0x2p+0") != 0) return 25;
    if (fesetround(FE_UPWARD) != 0 ||
        format_narrow(0, STANDARD_ROUNDING, buffer, sizeof(buffer),
            "%.0f %.0f", 0.25, -0.25) != 4 ||
        strcmp(buffer, "1 -0") != 0 || fesetround(FE_TONEAREST) != 0) return 26;
    return 0;
}

static int check_stream(void)
{
    char bytes[8];
    FILE *stream = tmpfile();
    if (stream == NULL || format_stream(stream, "%s:%03d", "W", 7) != 5)
        return 30;
    rewind(stream);
    if (fread(bytes, 1, 5, stream) != 5 || memcmp(bytes, "W:007", 5) != 0)
        return 31;
    return fclose(stream) == 0 ? 0 : 32;
}

int main(void)
{
    int result = check_buffers();
    if (result == 0) result = check_validation();
    if (result == 0) result = check_formats();
    if (result == 0) result = check_stream();
    return result;
}
