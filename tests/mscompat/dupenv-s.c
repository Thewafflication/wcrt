/** @file dupenv-s.c @brief Checks independently owned environment values. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define TEST_WINAPI __attribute__((stdcall))
#else
#define TEST_WINAPI __stdcall
#endif

__declspec(dllimport) int TEST_WINAPI SetEnvironmentVariableA(
    const char *, const char *);

int main(void)
{
    const char name[] = "WCRT_TC_0111_Env";
    const char missing[] = "WCRT_TC_0111_Missing";
    static char large[20001];
    char *value = large;
    char *second;
    size_t count = 999;

    if (_dupenv_s(&value, &count, NULL) != EINVAL || errno != EINVAL ||
        value != NULL || count != 0) return 1;
    if (_dupenv_s(NULL, NULL, name) != EINVAL || errno != EINVAL) return 2;
    SetEnvironmentVariableA(missing, NULL);
    errno = EDOM;
    if (_dupenv_s(&value, &count, missing) != 0 || value != NULL ||
        count != 0 || errno != EDOM) return 3;
    if (!SetEnvironmentVariableA(name, "")) return 4;
    if (_dupenv_s(&value, &count, name) != 0 || value == NULL ||
        count != 1 || value[0] != '\0' || errno != EDOM) return 5;
    free(value);
    memset(large, 'Q', sizeof(large) - 1);
    if (!SetEnvironmentVariableA(name, large)) return 6;
    if (_dupenv_s(&value, &count, "wcrt_tc_0111_env") != 0 || value == NULL ||
        count != sizeof(large) || memcmp(value, large, count) != 0) return 7;
    value[0] = 'R';
    if (_dupenv_s(&second, NULL, name) != 0 || second == NULL ||
        second == value || strcmp(second, large) != 0)
        return 8;
    if (!SetEnvironmentVariableA(name, "new") || value[0] != 'R' ||
        strcmp(second, large) != 0) return 9;
    free(second);
    free(value);
    if (!SetEnvironmentVariableA(name, NULL)) return 10;
    if (_dupenv_s(&value, &count, name) != 0 || value != NULL ||
        count != 0 || errno != EDOM) return 11;
    return 0;
}
