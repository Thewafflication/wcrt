/** @file gnu-crt.c @brief Verifies selected GNU archive C runtime entry points. */
#include <string.h>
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
    return 0;
}
