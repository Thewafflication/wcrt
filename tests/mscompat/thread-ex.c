/** @file thread-ex.c @brief Checks Microsoft-compatible thread startup and
 * exit. */
#include <errno.h>
#include <process.h>
#include <stddef.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_TEST_WINAPI __attribute__((stdcall))
#else
#define WCRT_TEST_WINAPI __stdcall
#endif

__declspec(dllimport) int WCRT_TEST_WINAPI CloseHandle(void *handle);
__declspec(dllimport) unsigned long WCRT_TEST_WINAPI ResumeThread(void *handle);
__declspec(dllimport) unsigned long WCRT_TEST_WINAPI GetCurrentThreadId(void);
__declspec(dllimport) int WCRT_TEST_WINAPI GetExitCodeThread(
    void *handle, unsigned long *code);
__declspec(dllimport) unsigned long WCRT_TEST_WINAPI WaitForSingleObject(
    void *handle, unsigned long milliseconds);

typedef char wcrt_handle_is_pointer_sized[
    sizeof(wcrt_thread_handle_t) == sizeof(void *) ? 1 : -1];

struct thread_input {
    unsigned int code;
    unsigned long identifier;
    int explicit_exit;
};

static unsigned int WCRT_TEST_WINAPI worker(void *argument)
{
    struct thread_input *input = (struct thread_input *)argument;
    input->identifier = GetCurrentThreadId();
    if (input->explicit_exit) {
        _endthreadex(input->code);
        return 99;
    }
    return input->code;
}

static int run_thread(unsigned int flags, int explicit_exit)
{
    void *handle;
    unsigned int identifier = 0;
    unsigned long exit_code = 0;
    static struct thread_input input;
    int result = 0;

    input.code = 0xfedcba98U;
    input.identifier = 0;
    input.explicit_exit = explicit_exit;
    handle = (void *)_beginthreadex(NULL, flags & 0x10000U ? 65536U : 0,
        worker, &input, flags,
        explicit_exit ? NULL : &identifier);
    if (handle == NULL) return 1;
    if (flags & 4U) {
        if (WaitForSingleObject(handle, 0) != 258UL) result = 2;
        if (ResumeThread(handle) != 1UL) result = 3;
    }
    if (WaitForSingleObject(handle, 10000UL) != 0) {
        CloseHandle(handle);
        /* Keep input valid until the process exits, even if the thread is hung.
         */
        return 4;
    }
    if (!GetExitCodeThread(handle, &exit_code) || exit_code != input.code)
        result = 5;
    if (input.identifier == 0 ||
        (!explicit_exit && identifier != input.identifier))
        result = 6;
    if (!CloseHandle(handle)) result = 7;
    return result;
}

int main(void)
{
    unsigned int identifier = 123;
    if (_beginthreadex(NULL, 0, NULL, NULL, 0, &identifier) != 0 ||
        errno != EINVAL || identifier != 123) return 1;
    if (_beginthreadex(NULL, 0, worker, NULL, 8U, &identifier) != 0 ||
        errno != EINVAL || identifier != 123) return 2;
    if (run_thread(0, 0)) return 3;
    if (run_thread(0x10004U, 0)) return 4;
    if (run_thread(0, 1)) return 5;
    return 0;
}
