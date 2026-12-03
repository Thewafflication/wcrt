/** @file wide-string-compat.c @brief Checks WFC's wide comparison and copy
 * APIs. */
#include <string.h>

int main(void)
{
    const wchar_t fragment[] = { L'a', L'B', L'c', L'D' };
    const wchar_t high_left[] = { (wchar_t)0xd800, 0 };
    const wchar_t high_right[] = { (wchar_t)0xe000, 0 };
    wchar_t guarded[] = { L'L', L'X', L'X', L'X', L'R' };
    wchar_t *output = guarded + 1;
    errno = EDOM;
    if (_wcsicmp(L"AwBc", L"aWbC") != 0 || _wcsicmp(L"[", L"A") >= 0 ||
        _wcsicmp(L"Ab", L"ABC") >= 0 || _wcsicmp(high_left, high_right) >= 0 ||
        errno != EDOM) return 1;
    if (_wcsnicmp(fragment, L"ABxy", 2) != 0 || _wcsnicmp(NULL, NULL, 0) != 0 ||
        _wcsicmp(NULL, L"a") != _NLSCMPERROR || errno != EINVAL) return 2;
    if (wcsnlen(NULL, 0) != 0 || wcsnlen(fragment, 4) != 4 ||
        wcsnlen(L"ABC", 5) != 3)
        return 3;
    errno = EDOM;
    if (wcsncpy_s(output, 3, fragment, 2) != 0 || output[0] != L'a' ||
        output[1] != L'B' || output[2] != 0 || errno != EDOM) return 4;
    if (wcsncpy_s(output, 3, fragment, _TRUNCATE) != STRUNCATE ||
        output[0] != L'a' || output[1] != L'B' || output[2] != 0 ||
        errno != EDOM)
        return 5;
    output[2] = L'X';
    if (wcsncpy_s(output, 3, L"a", _TRUNCATE) != 0 || output[0] != L'a' ||
        output[1] != 0 || output[2] != L'X' || errno != EDOM) return 6;
    if (wcsncpy_s(output, 3, fragment, 3) != ERANGE || output[0] != 0 ||
        errno != ERANGE) return 7;
    if (wcsncpy_s(output, 3, NULL, 1) != EINVAL || output[0] != 0 ||
        errno != EINVAL) return 8;
    errno = EDOM;
    if (wcsncpy_s(NULL, 0, NULL, 0) != 0 ||
        wcsncpy_s(output, 3, NULL, 0) != 0 || output[0] != 0 || errno != EDOM ||
        guarded[0] != L'L' || guarded[4] != L'R')
        return 9;
    return 0;
}
