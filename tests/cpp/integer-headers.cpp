/** @file integer-headers.cpp @brief C++11/20 integer and fundamental headers. */
#include <stddef.h>
#include <stdint.h>
#include <stddef.h>
#include <stdint.h>

static_assert(sizeof(wchar_t) == 2, "Windows wide character width");
static_assert(sizeof(ptrdiff_t) == sizeof(void *), "pointer difference width");
static_assert(sizeof(size_t) == sizeof(void *), "size width");
static_assert(ptrdiff_t(-1) < 0, "pointer difference signedness");

#ifdef WCRT_C89
#ifdef UINT64_MAX
#error WCRT_C89 must suppress the C99 integer surface in C++ too
#endif
#else
static_assert(sizeof(int8_t) == 1 && sizeof(uint8_t) == 1, "8-bit types");
static_assert(sizeof(int16_t) == 2 && sizeof(uint16_t) == 2, "16-bit types");
static_assert(sizeof(int32_t) == 4 && sizeof(uint32_t) == 4, "32-bit types");
static_assert(sizeof(int64_t) == 8 && sizeof(uint64_t) == 8, "64-bit types");
static_assert(sizeof(intptr_t) == sizeof(void *), "pointer-sized integers");
static_assert(sizeof(uintptr_t) == sizeof(void *), "unsigned pointer width");
static_assert(int64_t(-1) < 0 && uint64_t(-1) == UINT64_MAX, "signedness");
static_assert(INTMAX_C(42) == 42 && UINTMAX_C(42) == 42, "integer constants");
static_assert(SIZE_MAX == size_t(-1), "size limit");
static_assert(WCHAR_MIN == 0 && WCHAR_MAX == 65535, "wide character limits");
#endif

struct header_record { char first; void *second; };
static_assert(offsetof(header_record, second) >= sizeof(char), "constant offset");
