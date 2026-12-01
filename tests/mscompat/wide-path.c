/** @file wide-path.c @brief Runs the native UTF-16 path and stream checks. */
#include <direct.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_TEST_WINAPI __attribute__((stdcall))
#else
#define WCRT_TEST_WINAPI __stdcall
#endif

__declspec(dllimport) int WCRT_TEST_WINAPI DeleteFileW(const wchar_t *path);
__declspec(dllimport) int WCRT_TEST_WINAPI RemoveDirectoryW(const wchar_t *path);

static const wchar_t directory[] = L"wcrt-\x6c34";
static const wchar_t filename[] = L"stream-\xd83d\xde80.bin";

static int check_stream(void)
{
    FILE *stream;
    char text[4] = {0};
    int failed;

    if (_wfopen(filename, L"rb") != NULL || errno != ENOENT) return 1;
    if (_wfopen(filename, L"rbbb") != NULL || errno != EINVAL) return 2;
    if (_wfopen(filename, L"r\x0100") != NULL || errno != EINVAL) return 3;
    stream = _wfopen(filename, L"wb+");
    if (stream == NULL) return 4;
    failed = fwrite("A\n", 1, 2, stream) != 2;
    if (fclose(stream) != 0 || failed) return 5;

    stream = _wfopen(filename, L"ab");
    if (stream == NULL) return 6;
    failed = fputc('B', stream) != 'B';
    if (fclose(stream) != 0 || failed) return 7;

    stream = _wfopen(filename, L"rb");
    if (stream == NULL) return 8;
    failed = fread(text, 1, 3, stream) != 3 || strcmp(text, "A\nB") != 0;
    if (fclose(stream) != 0 || failed) return 9;
    return 0;
}

int main(int count, char **arguments)
{
    wchar_t small[1];
    wchar_t *current;
    size_t current_length;
    size_t name_length = sizeof(directory) / sizeof(directory[0]) - 1;
    int result;

    if (count != 2 || _chdir(arguments[1]) != 0) return 10;
    if (_wmkdir(NULL) != -1 || errno != EINVAL ||
        _wchdir(NULL) != -1 || errno != EINVAL) return 11;
    if (_wmkdir(directory) != 0) return 12;
    if (_wmkdir(directory) != -1 || errno != EEXIST) return 13;
    if (_wchdir(directory) != 0) return 14;
    if (_wgetcwd(small, 1) != NULL || errno != ERANGE) return 15;
    current = _wgetcwd(NULL, 0);
    if (!current) return 16;
    current_length = wcslen(current);
    result = current_length < name_length ||
        wcscmp(current + current_length - name_length, directory) != 0;
    free(current);
    if (result) return 17;
    result = check_stream();
    if (result) return result;
    if (!DeleteFileW(filename) || _wchdir(L"..") != 0 ||
        !RemoveDirectoryW(directory)) return 18;
    return 0;
}
