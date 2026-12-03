/** @file process-exit.c @brief Exercises normal and quick process callbacks. */

#include <process.h>
#include <stdlib.h>
#include <string.h>

static int order;
static int count;

#if defined(__TINYC__) || defined(__GNUC__)
#define TEST_WINAPI __attribute__((stdcall))
#else
#define TEST_WINAPI __stdcall
#endif

__declspec(dllimport) unsigned long TEST_WINAPI WaitForSingleObject(
    void *, unsigned long);
__declspec(dllimport) int TEST_WINAPI GetExitCodeThread(
    void *, unsigned long *);
__declspec(dllimport) int TEST_WINAPI CloseHandle(void *);

static void fail(void) { _exit(98); }
static void count_callback(void) { ++count; }
static void first_callback(void) { order = order * 10 + 1; }
static void newly_registered(void) { order = order * 10 + 3; }

static void second_callback(void)
{
    if (count != 70) fail();
    order = order * 10 + 2;
    if (_crt_atexit(newly_registered) != 0) fail();
}

static void check_quick_callbacks(void)
{
    _exit(order == 1 ? 37 : 96);
}

static void check_final_normal_callback(void)
{
    _exit(order == 231 && count == 199 ? 23 : 97);
}

static unsigned int TEST_WINAPI register_from_thread(void *unused)
{
    unsigned int index;
    (void)unused;
    for (index = 0; index < 32; ++index) {
        if (_crt_atexit(count_callback) != 0) return 1;
    }
    return 0;
}

static int register_concurrently(void)
{
    void *workers[4];
    unsigned int index;
    unsigned long status;
    for (index = 0; index < 4; ++index) {
        workers[index] = (void *)_beginthreadex(
            NULL, 0, register_from_thread, NULL, 0, NULL);
        if (workers[index] == NULL) return -1;
    }
    for (index = 0; index < 4; ++index) {
        if (WaitForSingleObject(workers[index], 5000) != 0 ||
            !GetExitCodeThread(workers[index], &status) || status != 0 ||
            !CloseHandle(workers[index])) return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int index;

    if (argc != 2 || _crt_atexit(NULL) != 0 ||
        _crt_at_quick_exit(NULL) != 0) return 1;

    if (strcmp(argv[1], "quick") == 0) {
        if (_crt_atexit(fail) != 0 ||
            at_quick_exit(check_quick_callbacks) != 0 ||
            _crt_at_quick_exit(first_callback) != 0)
            return 2;
        quick_exit(99);
    }
    if (strcmp(argv[1], "quick-status") == 0) {
        if (_crt_atexit(fail) != 0) return 3;
        quick_exit(29);
    }

    if (strcmp(argv[1], "normal") != 0 || atexit(first_callback) != 0 ||
        _crt_atexit(second_callback) != 0 || _crt_at_quick_exit(fail) != 0)
        return 4;
    for (index = 0; index < 70; ++index) {
        if (atexit(count_callback) != 0) return 5;
    }
    _c_exit();
    if (order != 0 || count != 0) return 6;
    _cexit();
    if (order != 231 || count != 70) return 7;
    _cexit();
    if (order != 231 || count != 70) return 8;
    if (register_concurrently() != 0) return 11;
    _cexit();
    if (order != 231 || count != 198) return 12;
    if (atexit(check_final_normal_callback) != 0 || atexit(count_callback) != 0)
        return 9;
    exit(99);
    return 10;
}
