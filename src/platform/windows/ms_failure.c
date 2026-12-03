/** @file ms_failure.c @brief Implements Microsoft runtime failure entry points.
 */

#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <windows.h>

#include "../../internal/lock.h"
#include "../../internal/ms_thread.h"
#include "../../internal/signal.h"
#include "../../internal/stdlib.h"

#define WCRT_PF_FASTFAIL_AVAILABLE 23U
#define WCRT_FAST_FAIL_INVALID_ARG 5U
#define WCRT_STATUS_FAST_FAIL 0xc0000409UL
#define WCRT_STATUS_INVALID_CRUNTIME_PARAMETER 0xc0000417UL

static struct wcrt_lock wcrt_invalid_handler_lock;
static _invalid_parameter_handler wcrt_invalid_handler;

_invalid_parameter_handler __cdecl _set_invalid_parameter_handler(
    _invalid_parameter_handler handler)
{
    _invalid_parameter_handler previous = NULL;
    if (__wcrt_lock_acquire(&wcrt_invalid_handler_lock) == 0) {
        previous = wcrt_invalid_handler;
        wcrt_invalid_handler = handler;
        __wcrt_lock_release(&wcrt_invalid_handler_lock);
    } else {
        errno = ENOMEM;
    }
    return previous;
}

_invalid_parameter_handler __cdecl _get_invalid_parameter_handler(void)
{
    _invalid_parameter_handler handler = NULL;
    if (__wcrt_lock_acquire(&wcrt_invalid_handler_lock) == 0) {
        handler = wcrt_invalid_handler;
        __wcrt_lock_release(&wcrt_invalid_handler_lock);
    }
    return handler;
}

_invalid_parameter_handler __cdecl _set_thread_local_invalid_parameter_handler(
    _invalid_parameter_handler handler)
{
    void *previous;
    if (__wcrt_exchange_thread_option(
            WCRT_THREAD_INVALID_PARAMETER, (void *)handler, &previous) != 0) {
        errno = ENOMEM;
        return NULL;
    }
    return (_invalid_parameter_handler)previous;
}

_invalid_parameter_handler __cdecl _get_thread_local_invalid_parameter_handler(
    void)
{
    return (_invalid_parameter_handler)__wcrt_get_thread_option(
        WCRT_THREAD_INVALID_PARAMETER);
}

void __cdecl _invalid_parameter(const wchar_t *expression,
    const wchar_t *function, const wchar_t *file, unsigned int line,
    size_t reserved)
{
    _invalid_parameter_handler handler =
        _get_thread_local_invalid_parameter_handler();
    if (handler == NULL) handler = _get_invalid_parameter_handler();
    if (handler == NULL)
        _invoke_watson(expression, function, file, line, reserved);
    else handler(expression, function, file, line, reserved);
}

void __cdecl _invalid_parameter_noinfo(void)
{
    _invalid_parameter(NULL, NULL, NULL, 0, 0);
}

void __cdecl _invalid_parameter_noinfo_noreturn(void)
{
    _invalid_parameter_noinfo();
    _invoke_watson(NULL, NULL, NULL, 0, 0);
}

void __wcrt_fail_fast(unsigned long reason, unsigned int fallback_status)
{
    typedef void(WINAPI * wcrt_raise_fast_fail)(
        PEXCEPTION_RECORD, PCONTEXT, DWORD);
    if (IsProcessorFeaturePresent(WCRT_PF_FASTFAIL_AVAILABLE)) {
        HMODULE kernel = GetModuleHandleA("kernel32.dll");
        wcrt_raise_fast_fail raise_fast_fail =
            kernel == NULL ? NULL
                           : (wcrt_raise_fast_fail)GetProcAddress(
                                 kernel, "RaiseFailFastException");
        if (raise_fast_fail != NULL) {
            EXCEPTION_RECORD record = {0};
            record.ExceptionCode = WCRT_STATUS_FAST_FAIL;
            record.ExceptionFlags = EXCEPTION_NONCONTINUABLE;
            record.ExceptionAddress = (void *)(uintptr_t)__wcrt_fail_fast;
            record.NumberParameters = 1;
            record.ExceptionInformation[0] = reason;
            raise_fast_fail(&record, NULL, 0);
        }
    }

    TerminateProcess(GetCurrentProcess(), fallback_status);
    ExitProcess(fallback_status);
}

void __cdecl _invoke_watson(const wchar_t *expression, const wchar_t *function,
    const wchar_t *file, unsigned int line, size_t reserved)
{
    (void)expression;
    (void)function;
    (void)file;
    (void)line;
    (void)reserved;
    __wcrt_fail_fast(
        WCRT_FAST_FAIL_INVALID_ARG, WCRT_STATUS_INVALID_CRUNTIME_PARAMETER);
}

int __cdecl _seh_filter_dll(
    unsigned long code, struct _EXCEPTION_POINTERS *exception)
{
    /* DLL startup leaves native faults to the Windows exception dispatcher.
     * MSVC C++ exceptions also have no entry in the CRT's C signal table. */
    (void)code;
    (void)exception;
    return EXCEPTION_CONTINUE_SEARCH;
}

/* NTSTATUS values and the corresponding Microsoft SIGFPE subtypes. */
static const struct {
    unsigned long exception;
    int subtype;
} wcrt_floating_exceptions[] = {
    {0xc000008dUL, 0x82}, /* Denormal operand */
    {0xc000008eUL, 0x83}, /* Divide by zero */
    {0xc000008fUL, 0x86}, /* Inexact result */
    {0xc0000090UL, 0x81}, /* Invalid operation */
    {0xc0000091UL, 0x84}, /* Overflow */
    {0xc0000092UL, 0x8a}, /* Stack check */
    {0xc0000093UL, 0x85}, /* Underflow */
    {0xc00002b4UL, 0x8e}, /* Multiple faults */
    {0xc00002b5UL, 0x8d}  /* Multiple traps */
};

int __cdecl _seh_filter_exe(
    unsigned long code, struct _EXCEPTION_POINTERS *exception)
{
    wcrt_signal_handler handler;
    int signal_number;
    int subtype = 0;
    (void)exception;

    if (code == EXCEPTION_ACCESS_VIOLATION) {
        signal_number = SIGSEGV;
    } else if (code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_PRIV_INSTRUCTION) {
        signal_number = SIGILL;
    } else {
        size_t index;
        for (index = 0; index < sizeof(wcrt_floating_exceptions) /
            sizeof(wcrt_floating_exceptions[0]); ++index) {
            if (wcrt_floating_exceptions[index].exception == code) {
                subtype = wcrt_floating_exceptions[index].subtype;
                break;
            }
        }
        if (subtype == 0) return EXCEPTION_CONTINUE_SEARCH;
        signal_number = SIGFPE;
    }
    handler = __wcrt_take_signal_handler(signal_number);
    if (handler == SIG_DFL || handler == SIG_ERR)
        return EXCEPTION_CONTINUE_SEARCH;
    if (handler == SIG_IGN) return EXCEPTION_CONTINUE_EXECUTION;
    if (signal_number == SIGFPE) {
        /* The Windows C ABI also permits the legacy two-argument handler. */
        ((void (__cdecl *)(int, int))handler)(signal_number, subtype);
    } else {
        handler(signal_number);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}
