/** @file wide-consumer.cpp @brief Direct C++11/20 wide C ABI consumer. */
#include <wchar.h>
#include <wctype.h>
#include <errno.h>
#include <stdlib.h>

extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned long);

static int consume_wide()
{
    wchar_t memory[16] = {};
    wcscpy(memory, L"Wide");
    if (wcslen(memory) != 4 || wcscmp(memory, L"Wide") != 0) return 1;
    wmemmove(memory + 1, memory, 4);
    if (wmemcmp(memory, L"WWide", 5) != 0) return 2;
    if (!iswalpha(L'W') || towlower(L'W') != L'w' || towupper(L'w') != L'W') return 3;
    if (!iswctype(L'7', wctype("digit")) ||
        towctrans(L'W', wctrans("tolower")) != L'w') return 4;
    if (btowc(EOF) != WEOF || wctob(WEOF) != EOF || towlower(WEOF) != WEOF ||
        iswctype(WEOF, wctype("alpha"))) return 15;
    mbstate_t state = {};
    wchar_t decoded = 0;
    if (!mbsinit(&state) || mbrtowc(&decoded, "A", 1, &state) != 1 || decoded != L'A') return 5;
    char encoded[4] = {};
    if (wcrtomb(encoded, L'B', &state) != 1 || encoded[0] != 'B') return 6;
    wchar_t *end = nullptr;
    if (wcstoll(L"-9223372036854775807!", &end, 10) != -9223372036854775807LL || *end != L'!') return 7;
    if (wcstoull(L"18446744073709551615!", &end, 10) != UINT64_MAX || *end != L'!') return 8;
    if (wcstold(L"1.5!", &end) != 1.5L || *end != L'!') return 9;
    if (swprintf(memory, 16, L"%ls:%d", L"cpp", 42) != 6 || wcscmp(memory, L"cpp:42") != 0) return 10;
    int number = 0;
    if (swscanf(L"42", L"%d", &number) != 1 || number != 42) return 11;
    FILE *stream = tmpfile();
    if (!stream) return 12;
    const bool wrote = fputws(L"wide", stream) >= 0 && fflush(stream) == 0;
    rewind(stream);
    const bool read = fgetws(memory, 16, stream) != nullptr && wcscmp(memory, L"wide") == 0;
    const bool closed = fclose(stream) == 0;
    if (!wrote || !read || !closed) return 13;
    errno = 0;
    decoded = L'X';
    if (mbrtowc(&decoded, "", 1, &state) != 0 || decoded != 0 || !mbsinit(&state)) return 14;
    return 0;
}

extern "C" void wcrt_cpp_entry()
{
    const int status = consume_wide();
    if (status) ExitProcess(static_cast<unsigned long>(status));
    if (fputs("WCRT C++ wide ABI consumer passed\n", stdout) < 0) ExitProcess(90);
    exit(0);
}
