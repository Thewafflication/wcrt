/** @file narrow-environment.c @brief Checks the WFC environment vector ABI. */
#include <errno.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define TEST_WINAPI __attribute__((stdcall))
#else
#define TEST_WINAPI __stdcall
#endif

__declspec(dllimport) int TEST_WINAPI SetEnvironmentVariableW(
    const wchar_t *, const wchar_t *);
__declspec(dllimport) unsigned long TEST_WINAPI WaitForSingleObject(
    void *, unsigned long);
__declspec(dllimport) int TEST_WINAPI CloseHandle(void *);

static unsigned int TEST_WINAPI read_environment(void *result)
{
    *(char ***)result = _get_initial_narrow_environment();
    return 0;
}

int main(void)
{
    const wchar_t fixture[] = L"WCRT_TC_0115_Value";
    const char prefix[] = "WCRT_TC_0115_Value=";
    const wchar_t wide_value[] = { L'a', 0xe9, L'z', 0 };
    const char *test_value = NULL;
    char **first;
    char **second;
    char **entry;
    char *value;
    char *replacement[] = { NULL };
    void *worker;

    if (!SetEnvironmentVariableW(fixture, wide_value)) return 1;
    worker = (void *)_beginthreadex(NULL, 0, read_environment, &first, 0, NULL);
    if (worker == NULL) return 2;
    second = _get_initial_narrow_environment();
    if (WaitForSingleObject(worker, 5000) != 0 || !CloseHandle(worker))
        return 3;
    if (first == NULL || first != second || first != _environ) return 4;
    for (entry = first; *entry != NULL; ++entry) {
        if (**entry == '=' || strchr(*entry, '=') == NULL) return 5;
        if (strncmp(*entry, prefix, sizeof(prefix) - 1) == 0)
            test_value = *entry + sizeof(prefix) - 1;
    }
    if (test_value == NULL ||
        _dupenv_s(&value, NULL, "WCRT_TC_0115_Value") != 0 || value == NULL ||
        strcmp(value, test_value) != 0)
        return 6;
    free(value);
    if (!SetEnvironmentVariableW(fixture, L"changed")) return 7;
    errno = EDOM;
    if (strcmp(test_value, "changed") == 0 ||
        _initialize_narrow_environment() != 0 || errno != EDOM ||
        _get_initial_narrow_environment() != first)
        return 8;
    _environ = replacement;
    if (_environ != replacement || _get_initial_narrow_environment() != first)
        return 9;
    _environ = first;
    if (!SetEnvironmentVariableW(fixture, NULL)) return 10;
    return 0;
}
