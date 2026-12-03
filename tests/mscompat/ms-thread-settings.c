/** @file ms-thread-settings.c @brief Exercises WFC thread locale and validation
 * handlers. */

#define WIN32_LEAN_AND_MEAN
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <windows.h>

static int global_calls;
static int local_calls;

static void __cdecl global_handler(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    size_t reserved)
{
    if (expression == NULL && function == NULL && file == NULL && line == 0 &&
        reserved == 0) {
        ++global_calls;
    }
}

static void __cdecl local_handler(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    size_t reserved)
{
    if (expression && function && file && line == 7 && reserved == 8)
        ++local_calls;
}

static DWORD WINAPI check_independent_thread(void *unused)
{
    (void)unused;
    if (_configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE ||
        _get_thread_local_invalid_parameter_handler() != NULL) return 1;
    _invalid_parameter_noinfo();
    if (_configthreadlocale(_ENABLE_PER_THREAD_LOCALE) !=
        _DISABLE_PER_THREAD_LOCALE)
        return 2;
    if (_set_thread_local_invalid_parameter_handler(global_handler) != NULL)
        return 3;
    if (_get_thread_local_invalid_parameter_handler() != global_handler)
        return 4;
    return 0;
}

static int check_current_module(void)
{
    DWORD worker_status;
    HANDLE worker;

    SetLastError(1234);
    if (_configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE ||
        GetLastError() != 1234 ||
        _configthreadlocale(-1) != _DISABLE_PER_THREAD_LOCALE)
        return 1;
    if (_configthreadlocale(_ENABLE_PER_THREAD_LOCALE) !=
            _DISABLE_PER_THREAD_LOCALE ||
        _configthreadlocale(0) != _ENABLE_PER_THREAD_LOCALE)
        return 2;
    if (_set_invalid_parameter_handler(global_handler) != NULL ||
        _get_invalid_parameter_handler() != global_handler) return 3;
    errno = 0;
    if (_configthreadlocale(99) != -1 || errno != EINVAL || global_calls != 1 ||
        _configthreadlocale(0) != _ENABLE_PER_THREAD_LOCALE) return 4;
    if (_set_thread_local_invalid_parameter_handler(local_handler) != NULL)
        return 5;

    worker = CreateThread(NULL, 0, check_independent_thread, NULL, 0, NULL);
    if (worker == NULL || WaitForSingleObject(worker, 5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(worker, &worker_status) || worker_status != 0 ||
        !CloseHandle(worker) || global_calls != 2) return 6;
    if (_get_thread_local_invalid_parameter_handler() != local_handler ||
        _configthreadlocale(0) != _ENABLE_PER_THREAD_LOCALE) return 7;
    _invalid_parameter(L"a", L"b", L"c", 7, 8);
    if (local_calls != 1 || global_calls != 2) return 8;
    if (_set_thread_local_invalid_parameter_handler(NULL) != local_handler ||
        _set_invalid_parameter_handler(NULL) != global_handler ||
        _configthreadlocale(_DISABLE_PER_THREAD_LOCALE) !=
            _ENABLE_PER_THREAD_LOCALE ||
        _configthreadlocale(0) != _DISABLE_PER_THREAD_LOCALE)
        return 9;
    return 0;
}

static int check_reloaded_dll(const char *path)
{
    typedef int (__cdecl *config_locale_function)(int);
    typedef _invalid_parameter_handler(__cdecl * set_handler_function)(
        _invalid_parameter_handler);
    int index;
    for (index = 0; index < 1200; ++index) {
        HMODULE dll = LoadLibraryA(path);
        config_locale_function configure;
        set_handler_function set_handler;
        if (dll == NULL) return 10;
        configure =
            (config_locale_function)GetProcAddress(dll, "_configthreadlocale");
        set_handler = (set_handler_function)GetProcAddress(
            dll, "_set_thread_local_invalid_parameter_handler");
        if (configure == NULL || set_handler == NULL ||
            configure(_ENABLE_PER_THREAD_LOCALE) !=
                _DISABLE_PER_THREAD_LOCALE ||
            set_handler(global_handler) != NULL)
            return 11;
        if (!FreeLibrary(dll) || GetModuleHandleA(path) != NULL) return 12;
    }
    return 0;
}

int main(int argc, char **argv)
{
    return argc == 2 ? check_reloaded_dll(argv[1]) : check_current_module();
}
