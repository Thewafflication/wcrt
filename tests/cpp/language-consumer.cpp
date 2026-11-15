/**
 * @file language-consumer.cpp
 * @brief Exercises C++20 language and WCRT C ABI without a host C/C++ runtime.
 * @note The explicit entry point does not provide C++ static initialization,
 * exceptions, RTTI, TLS, or the C++ standard library.
 */

#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static_assert(__cplusplus >= 202002L);
static_assert(sizeof(wchar_t) == 2);
static_assert(sizeof(size_t) == sizeof(void *));
static_assert(sizeof(uint64_t) == 8);
static_assert(UINT64_MAX > UINT32_MAX);

struct record { char first; uint64_t second; };
static_assert(offsetof(record, second) >= 1);

template<class T> concept integer_sized = sizeof(T) >= sizeof(int);
template<integer_sized T> constexpr T twice(T value) { return value + value; }
static_assert(twice(21) == 42);

static int destroyed;
struct local_resource {
    ~local_resource() { destroyed = 1; }
};

extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned long);

static void on_exit()
{
    if (destroyed != 1 || errno != EDOM) ExitProcess(90);
    if (fputs("WCRT C++20 language/ABI consumer passed\n", stdout) < 0) ExitProcess(91);
}

static int consume()
{
    local_resource resource;
    char *memory = static_cast<char *>(malloc(32));
    if (memory == nullptr) return 1;
    strcpy(memory, "wcrt-cpp");
    const bool copied = strcmp(memory, "wcrt-cpp") == 0 && strlen(memory) == 8;
    free(memory);
    FILE *stream = tmpfile();
    if (stream == nullptr) return 2;
    const bool wrote = fputs("cpp", stream) >= 0 && fflush(stream) == 0;
    rewind(stream);
    char result[4] = {};
    const bool read = fread(result, 1, 3, stream) == 3 && strcmp(result, "cpp") == 0;
    const bool closed = fclose(stream) == 0;
    if (!copied || !wrote || !read || !closed) return 3;
    errno = EDOM;
    return 0;
}

extern "C" void wcrt_cpp_entry()
{
    const int status = consume();
    if (status != 0) ExitProcess(static_cast<unsigned long>(status));
    if (atexit(on_exit) != 0) ExitProcess(4);
    exit(0);
}
