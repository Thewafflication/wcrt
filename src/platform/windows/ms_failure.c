/** @file ms_failure.c @brief Implements Microsoft runtime failure entry points. */

#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <stdint.h>
#include <stdlib.h>
#include <windows.h>

#define WCRT_PF_FASTFAIL_AVAILABLE 23U
#define WCRT_FAST_FAIL_INVALID_ARG 5U
#define WCRT_STATUS_FAST_FAIL 0xc0000409UL
#define WCRT_STATUS_INVALID_CRUNTIME_PARAMETER 0xc0000417UL

void __cdecl _invoke_watson(const wchar_t *expression, const wchar_t *function,
    const wchar_t *file, unsigned int line, size_t reserved)
{
    typedef void (WINAPI *wcrt_raise_fast_fail)(PEXCEPTION_RECORD, PCONTEXT, DWORD);
    (void)expression;
    (void)function;
    (void)file;
    (void)line;
    (void)reserved;

    if (IsProcessorFeaturePresent(WCRT_PF_FASTFAIL_AVAILABLE)) {
        HMODULE kernel = GetModuleHandleA("kernel32.dll");
        wcrt_raise_fast_fail raise_fast_fail = kernel == NULL ? NULL :
            (wcrt_raise_fast_fail)GetProcAddress(kernel, "RaiseFailFastException");
        if (raise_fast_fail != NULL) {
            EXCEPTION_RECORD record = {0};
            record.ExceptionCode = WCRT_STATUS_FAST_FAIL;
            record.ExceptionFlags = EXCEPTION_NONCONTINUABLE;
            record.ExceptionAddress = (void *)(uintptr_t)_invoke_watson;
            record.NumberParameters = 1;
            record.ExceptionInformation[0] = WCRT_FAST_FAIL_INVALID_ARG;
            raise_fast_fail(&record, NULL, 0);
        }
    }

    TerminateProcess(GetCurrentProcess(), WCRT_STATUS_INVALID_CRUNTIME_PARAMETER);
    ExitProcess(WCRT_STATUS_INVALID_CRUNTIME_PARAMETER);
}

int __cdecl _seh_filter_dll(unsigned long code, struct _EXCEPTION_POINTERS *exception)
{
    /* DLL startup leaves native faults to the Windows exception dispatcher.
     * MSVC C++ exceptions also have no entry in the CRT's C signal table. */
    (void)code;
    (void)exception;
    return EXCEPTION_CONTINUE_SEARCH;
}
