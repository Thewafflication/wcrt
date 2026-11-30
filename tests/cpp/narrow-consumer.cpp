/** @file narrow-consumer.cpp @brief C++20 C99 narrow C DLL ABI consumer. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned long);

static int render_twice(char *out, size_t size, const char *format, ...)
{
    va_list arguments, copied;
    va_start(arguments, format);
    va_copy(copied, arguments);
    const int needed = vsnprintf(nullptr, 0, format, arguments);
    const int written = vsnprintf(out, size, format, copied);
    va_end(copied);
    va_end(arguments);
    return needed == written ? written : -1;
}

static int scan_twice(const char *text, const char *format, ...)
{
    va_list arguments, copied;
    va_start(arguments, format);
    va_copy(copied, arguments);
    const int first = vsscanf(text, format, arguments);
    const int second = vsscanf(text, format, copied);
    va_end(copied);
    va_end(arguments);
    return first == second ? first : -1;
}

static int scan_stream(FILE *stream, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int result = vfscanf(stream, format, arguments);
    va_end(arguments);
    return result;
}

static int consume_narrow()
{
    if (!isblank(' ') || !isblank('\t') || isblank('\n') || isblank(EOF)) return 1;
    char *end = nullptr;
    if (strtoll("-9223372036854775807!", &end, 10) != -LLONG_MAX || *end != '!') return 2;
    if (strtoull("18446744073709551615!", &end, 10) != ULLONG_MAX || *end != '!') return 3;
    if (atoll("-42") != -42 || llabs(-42) != 42) return 4;
    const lldiv_t divided = lldiv(-29, 6);
    if (divided.quot != -4 || divided.rem != -5) return 5;
    if (strtof("1.25!", &end) != 1.25f || *end != '!') return 6;
    if (strtold("1.5!", &end) != 1.5L || *end != '!') return 7;
    void *allocation = malloc(sizeof(max_align_t));
    if (!allocation) return 14;
    const bool aligned = reinterpret_cast<uintptr_t>(allocation) % alignof(max_align_t) == 0;
    free(allocation);
    if (!aligned) return 15;
    char text[32] = {};
    if (render_twice(text, sizeof(text), "%lld:%s:%.1Lf", 42LL, "cpp", 1.5L) != 10 ||
        strcmp(text, "42:cpp:1.5") != 0) return 8;
    char tiny[4] = {};
    if (snprintf(tiny, sizeof(tiny), "%s", "abcdef") != 6 || strcmp(tiny, "abc") != 0) return 9;
    long long parsed = 0;
    if (scan_twice("-42", "%lld", &parsed) != 1 || parsed != -42) return 10;
    FILE *stream = tmpfile();
    if (!stream) return 11;
    const bool wrote = fputs("41 7", stream) >= 0 && fflush(stream) == 0;
    rewind(stream);
    int first = 0, second = 0;
    const bool read = scan_stream(stream, "%d %d", &first, &second) == 2 && first == 41 && second == 7;
    const bool closed = fclose(stream) == 0;
    if (!wrote || !read || !closed) return 12;
    errno = 0;
    if (strtoll("9223372036854775808", &end, 10) != LLONG_MAX || errno != ERANGE) return 13;
    return 0;
}

extern "C" void wcrt_cpp_entry()
{
    const int status = consume_narrow();
    if (status) ExitProcess(static_cast<unsigned long>(status));
    if (fputs("WCRT C++ narrow ABI consumer passed\n", stdout) < 0) ExitProcess(90);
    exit(0);
}
