/** @file beginthreadex.c @brief Windows thread adapters for GNU runtime users.
 */
#define WCRT_POSIX 1
#include <errno.h>
#include <process.h>
#include <stdlib.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

#define WCRT_CREATE_SUSPENDED 0x00000004U
#define WCRT_STACK_SIZE_RESERVATION 0x00010000U
#define WCRT_ERROR_INVALID_PARAMETER 87UL
#define WCRT_ERROR_MAX_THREADS 164UL
#define WCRT_ERROR_NOT_ENOUGH_QUOTA 1816UL

__declspec(dllimport) void *WCRT_WINAPI CreateThread(void *attributes,
    size_t stack_size, unsigned long (WCRT_WINAPI *entry)(void *),
    void *argument, unsigned long flags, unsigned long *identifier);
__declspec(dllimport) void WCRT_WINAPI ExitThread(unsigned long status);
__declspec(dllimport) unsigned long WCRT_WINAPI GetLastError(void);

struct wcrt_ms_thread_start {
    wcrt_thread_entry_t routine;
    void *argument;
};

static unsigned long WCRT_WINAPI wcrt_ms_thread_entry(void *argument)
{
    struct wcrt_ms_thread_start *start =
        (struct wcrt_ms_thread_start *)argument;
    struct wcrt_ms_thread_start call = *start;
    free(start);
    return call.routine(call.argument);
}

wcrt_thread_handle_t __cdecl _beginthreadex(void *security,
    unsigned int stack_size, wcrt_thread_entry_t start, void *argument,
    unsigned int flags, unsigned int *thread_id)
{
    struct wcrt_ms_thread_start *call;
    unsigned long identifier;
    unsigned long error;
    void *handle;

    if (start == NULL || (flags & ~(WCRT_CREATE_SUSPENDED |
        WCRT_STACK_SIZE_RESERVATION)) != 0) {
        errno = EINVAL;
        return 0;
    }
    call = (struct wcrt_ms_thread_start *)malloc(sizeof(*call));
    if (call == NULL) {
        errno = ENOMEM;
        return 0;
    }
    call->routine = start;
    call->argument = argument;
    handle = CreateThread(security, stack_size, wcrt_ms_thread_entry, call,
        flags, thread_id != NULL ? &identifier : NULL);
    if (handle == NULL) {
        error = GetLastError();
        free(call);
        if (error == WCRT_ERROR_INVALID_PARAMETER) errno = EINVAL;
        else if (error == WCRT_ERROR_MAX_THREADS ||
            error == WCRT_ERROR_NOT_ENOUGH_QUOTA) errno = EAGAIN;
        else errno = EACCES;
        return 0;
    }
    if (thread_id != NULL) *thread_id = (unsigned int)identifier;
    return (wcrt_thread_handle_t)handle;
}

void __cdecl _endthreadex(unsigned int status)
{
    ExitThread(status);
}
