/** @file ms-termination.c @brief Exercises WFC startup and termination imports.
 */

#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <wcrt/ms_terminate.h>
#include <windows.h>

static int order;
static wcrt_terminate_handler_t expected_default;

static void WINAPI tls_exit(void *module, unsigned long reason, void *reserved)
{
    if (module != NULL || reason != DLL_PROCESS_DETACH || reserved != NULL)
        _exit(81);
    order = order * 10 + 1;
}

static void WINAPI forbidden_tls_exit(
    void *module, unsigned long reason, void *reserved)
{
    (void)module;
    (void)reason;
    (void)reserved;
    _exit(82);
}

static void normal_exit(void) { order = order * 10 + 2; }
static void custom_terminate(void) { _exit(42); }

static DWORD WINAPI check_worker(void *unused)
{
    (void)unused;
    if (_get_terminate() != expected_default ||
        _query_app_type() != _crt_gui_app)
        return 1;
    if (set_terminate(custom_terminate) != expected_default ||
        _get_terminate() != custom_terminate) return 2;
    return 0;
}

static int check_state(const char *entry)
{
    DWORD thread_status;
    HANDLE worker;
    _crt_app_type initial =
        strcmp(entry, "console") == 0 ? _crt_console_app : _crt_unknown_app;
#if defined(WCRT_DLL)
    HMODULE runtime = GetModuleHandleA("wcrt.dll");
    expected_default = runtime == NULL ? NULL :
        (wcrt_terminate_handler_t)GetProcAddress(runtime, "abort");
#else
    expected_default = abort;
#endif
    if (_query_app_type() != initial) return 1;
    _set_app_type(_crt_gui_app);
    if (_query_app_type() != _crt_gui_app || expected_default == NULL ||
        _get_terminate() != expected_default) return 2;
    worker = CreateThread(NULL, 0, check_worker, NULL, 0, NULL);
    if (worker == NULL || WaitForSingleObject(worker, 5000) != WAIT_OBJECT_0 ||
        !GetExitCodeThread(worker, &thread_status) || thread_status != 0 ||
        !CloseHandle(worker) || _get_terminate() != expected_default) return 3;
    if (set_terminate(custom_terminate) != expected_default ||
        set_terminate(NULL) != custom_terminate ||
        _get_terminate() != expected_default)
        return 4;
    _set_app_type(initial);

    _register_thread_local_exe_atexit_callback(NULL);
    _register_thread_local_exe_atexit_callback(tls_exit);
    if (_crt_atexit(normal_exit) != 0) return 5;
    _c_exit();
    if (order != 0) return 6;
    _cexit();
    if (order != 12) return 7;
    _cexit();
    return order == 121 ? 0 : 8;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "state") == 0) {
        return check_state(argv[2]);
    }
    if (argc != 2) return 20;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    if (strcmp(argv[1], "default") == 0) terminate();
    if (strcmp(argv[1], "custom") == 0) {
        set_terminate(custom_terminate);
        terminate();
    }
    if (strcmp(argv[1], "duplicate") == 0) {
        set_terminate(custom_terminate);
        _register_thread_local_exe_atexit_callback(tls_exit);
        _register_thread_local_exe_atexit_callback(tls_exit);
    }
    if (strcmp(argv[1], "quick") == 0) {
        _register_thread_local_exe_atexit_callback(forbidden_tls_exit);
        quick_exit(31);
    }
    return 21;
}
