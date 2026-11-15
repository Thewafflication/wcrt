/** @file wide-headers.cpp @brief C++ wide-header selection and scalar ABI. */
#include <wchar.h>
#include <wctype.h>
#include <wchar.h>
#include <wctype.h>

#ifdef WCRT_C89
#ifdef WEOF
#error WCRT_C89 must suppress the wide C99 surface in C++
#endif
#else
static_assert(sizeof(wchar_t) == 2, "Windows wide character width");
static_assert(sizeof(wint_t) == 4, "WCRT wide integer ABI");
static_assert(sizeof(mbstate_t) == 8, "WCRT conversion state ABI");
static_assert(sizeof(wctype_t) == 2 && sizeof(wctrans_t) == 2, "descriptor ABI");
static_assert(sizeof(long double) == 8, "WCRT extended scalar ABI");
static_assert(WEOF > 65535U, "WEOF distinct from every wide character");
static long double (*long_double_conversion)(const wchar_t *, wchar_t **) = wcstold;
static wint_t (*classification_mapping)(wint_t) = towlower;
void check_wide_declarations()
{
    (void)long_double_conversion;
    (void)classification_mapping;
}
#endif
