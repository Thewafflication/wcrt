/** @file wide-path.c @brief Runs the native UTF-16 path and stream checks. */
#include <direct.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <wchar.h>
#include <wcrt/gnu_crt.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_TEST_WINAPI __attribute__((stdcall))
#else
#define WCRT_TEST_WINAPI __stdcall
#endif

__declspec(dllimport) int WCRT_TEST_WINAPI DeleteFileW(const wchar_t *path);
__declspec(dllimport) int WCRT_TEST_WINAPI RemoveDirectoryW(
    const wchar_t *path);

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

static int check_descriptor(void)
{
    struct _stat64 status;
    struct __utimbuf64 times = { 2240611200LL, 2240611202LL };
    int fd;
    char buffer[4] = {0};

    if (_wstat64(filename, &status) != 0 || status.st_size != 3 ||
        (status.st_mode & _S_IFREG) == 0) return 19;
    if (_wchmod(filename, _S_IREAD) != 0 || _wstat64(filename, &status) != 0 ||
        (status.st_mode & _S_IWRITE))
        return 20;
    if (_wchmod(filename, _S_IREAD | _S_IWRITE) != 0 ||
        _wstat64(filename, &status) != 0 || !(status.st_mode & _S_IWRITE))
        return 21;
    if (_wopen(filename, _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY,
        _S_IREAD | _S_IWRITE) != -1 || errno != EEXIST) return 22;
    fd = _wopen(filename, _O_RDONLY | _O_BINARY);
    if (fd < 0) return 23;
    if (_read(fd, buffer, 3) != 3 || strcmp(buffer, "A\nB") != 0) {
        _close(fd);
        return 24;
    }
    if (_close(fd) != 0) return 25;
    if (!DeleteFileW(filename)) return 26;
    fd = _wopen(filename, _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY,
        _S_IREAD | _S_IWRITE);
    if (fd < 0 || _close(fd) != 0) return 27;
    if (_wstat64(filename, &status) != 0 || status.st_size != 0) return 28;
    if (_wutime64(filename, &times) != 0 || _wstat64(filename, &status) != 0 ||
        status.st_mtime != times.modtime) return 29;
    return 0;
}

static int check_directory(void)
{
    _WDIR *directory_handle;
    struct _wdirent *entry;
    int found = 0;
    int error;

    if (_wopendir(filename) != NULL || errno != ENOTDIR) return 30;
    directory_handle = _wopendir(L".\\");
    if (directory_handle == NULL) return 31;
    errno = 0;
    while ((entry = _wreaddir(directory_handle)) != NULL) {
        if (wcscmp(entry->d_name, filename) == 0) {
            found = entry->d_namlen == wcslen(filename) &&
                entry->d_ino == 0 && entry->d_reclen == 0;
        }
    }
    error = errno;
    if (_wclosedir(directory_handle) != 0 || error != 0 || !found) return 32;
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
    result = check_descriptor();
    if (result) return result;
    result = check_directory();
    if (result) return result;
    if (!DeleteFileW(filename) || _wchdir(L"..") != 0 ||
        !RemoveDirectoryW(directory)) return 18;
    return 0;
}
