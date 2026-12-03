/** @file wide-path-components.c @brief Exercises bounded UTF-16 path
 * components. */

#include <errno.h>
#include <stdlib.h>

static int equal_wide(const wchar_t *left, const wchar_t *right)
{
    while (*left != L'\0' && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

int main(void)
{
    wchar_t path[80];
    wchar_t drive[4];
    wchar_t directory[24];
    wchar_t filename[24];
    wchar_t extension[12];
    wchar_t long_name[281];
    wchar_t long_path[281];
    const wchar_t non_ascii[] = {0x03b1, 0xd83d, 0xde00, 0};
    size_t index;

    errno = EDOM;
    if (_wmakepath_s(path, 80, L"C:ignored", L"a/b", L"demo.tar", L"gz") != 0 ||
        !equal_wide(path, L"C:a/b\\demo.tar.gz") || errno != EDOM) return 1;
    if (_wsplitpath_s(
            path, drive, 4, directory, 24, filename, 24, extension, 12) != 0 ||
        !equal_wide(drive, L"C:") || !equal_wide(directory, L"a/b\\") ||
        !equal_wide(filename, L"demo.tar") || !equal_wide(extension, L".gz") ||
        errno != EDOM)
        return 2;
    if (_wmakepath_s(path, 4, NULL, NULL, non_ascii, L"") != 0 ||
        !equal_wide(path, non_ascii)) return 3;
    if (_wsplitpath_s(path, NULL, 0, NULL, 0, filename, 24, NULL, 0) != 0 ||
        !equal_wide(filename, non_ascii)) return 4;
    if (_wsplitpath_s(L"\\\\?\\C:\\parent.with.dot/.profile", drive, 4,
            directory, 24, filename, 24, extension, 12) != 0 ||
        drive[0] != 0 || filename[0] != 0 ||
        !equal_wide(directory, L"\\\\?\\C:\\parent.with.dot/") ||
        !equal_wide(extension, L".profile"))
        return 5;
    if (_wsplitpath_s(L"1:folder/", drive, 4, directory, 24, filename, 24,
            extension, 12) != 0 ||
        !equal_wide(drive, L"1:") || !equal_wide(directory, L"folder/") ||
        filename[0] != 0 || extension[0] != 0)
        return 6;
    if (_wmakepath_s(path, 1, L"", NULL, NULL, NULL) != 0 || path[0] != 0)
        return 7;
    path[0] = L'!';
    path[3] = L'!';
    if (_wmakepath_s(path, 3, NULL, NULL, non_ascii, NULL) != ERANGE ||
        errno != ERANGE || path[0] != 0 || path[3] != L'!') return 8;
    path[0] = L'!';
    if (_wmakepath_s(path, 0, NULL, NULL, NULL, NULL) != EINVAL ||
        errno != EINVAL || path[0] != L'!') return 9;
    drive[0] = directory[0] = filename[0] = extension[0] = L'!';
    extension[2] = L'!';
    if (_wsplitpath_s(L"X:foo/bar.ext", drive, 4, directory, 24, filename, 24,
            extension, 2) != ERANGE ||
        errno != ERANGE || drive[0] != 0 || directory[0] != 0 ||
        filename[0] != 0 || extension[0] != 0 || extension[2] != L'!')
        return 10;
    filename[0] = directory[0] = L'!';
    if (_wsplitpath_s(L"x", NULL, 0, directory, 24, filename, 0, NULL, 0) !=
            EINVAL ||
        errno != EINVAL || directory[0] != 0 || filename[0] != L'!')
        return 11;
    if (_wsplitpath_s(NULL, NULL, 0, NULL, 0, filename, 24, NULL, 0) !=
            EINVAL ||
        filename[0] != 0)
        return 12;
    if (_wsplitpath_s(L"x", NULL, 1, NULL, 0, NULL, 0, NULL, 0) != EINVAL)
        return 13;
    for (index = 0; index < 280; ++index) long_name[index] = L'a';
    long_name[280] = 0;
    if (_wmakepath_s(long_path, 281, NULL, NULL, long_name, NULL) != 0 ||
        !equal_wide(long_name, long_path)) return 14;
    return 0;
}
