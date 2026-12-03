/**
 * @file rand_s.c
 * @brief Generates secure random integers through the Windows system RNG.
 */

#define _CRT_RAND_S 1
#define WCRT_MS_ERRNO 1
#include <stdlib.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

__declspec(dllimport) unsigned int WCRT_WINAPI GetSystemDirectoryW(
    wchar_t *buffer, unsigned int capacity);
__declspec(dllimport) void *WCRT_WINAPI LoadLibraryW(const wchar_t *filename);
__declspec(dllimport) int WCRT_WINAPI FreeLibrary(void *module);
__declspec(dllimport) void *WCRT_WINAPI GetProcAddress(void *module,
    const char *name);

typedef unsigned char (WCRT_WINAPI *wcrt_system_random_fn)(
    void *buffer, unsigned long size);

errno_t rand_s(unsigned int *random_value)
{
    static const wchar_t suffix[] = L"\\advapi32.dll";
    wchar_t path[_MAX_PATH];
    unsigned int length;
    unsigned int index;
    unsigned int value;
    void *module;
    wcrt_system_random_fn generate;
    int success;

    if (random_value == NULL) {
        errno = EINVAL;
        return EINVAL;
    }
    *random_value = 0;
    length = GetSystemDirectoryW(path, _MAX_PATH);
    if (length != 0 &&
        length <= _MAX_PATH - sizeof(suffix) / sizeof(suffix[0])) {
        for (index = 0; index < sizeof(suffix) / sizeof(suffix[0]); ++index) {
            path[length + index] = suffix[index];
        }
        module = LoadLibraryW(path);
        if (module != NULL) {
            generate = (wcrt_system_random_fn)GetProcAddress(module,
                "SystemFunction036");
            success = generate != NULL && generate(&value, sizeof(value));
            FreeLibrary(module);
            if (success) {
                *random_value = value;
                return 0;
            }
        }
    }
    errno = EIO;
    return EIO;
}
