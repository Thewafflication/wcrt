/** @file ms_termination.c @brief Implements the Microsoft termination handlers.
 */

#include <errno.h>
#include <stdlib.h>
#include <wcrt/ms_terminate.h>

#include "internal/ms_thread.h"
#include "internal/stdlib.h"

#define WCRT_FAST_FAIL_FATAL_APP_EXIT 7U

wcrt_terminate_handler_t __cdecl _get_terminate(void)
{
    wcrt_terminate_handler_t handler =
        (wcrt_terminate_handler_t)__wcrt_get_thread_option(
            WCRT_THREAD_TERMINATE);
    return handler == NULL ? abort : handler;
}

wcrt_terminate_handler_t __cdecl set_terminate(wcrt_terminate_handler_t handler)
{
    void *previous;
    if (__wcrt_exchange_thread_option(
            WCRT_THREAD_TERMINATE, (void *)handler, &previous) != 0) {
        errno = ENOMEM;
        return abort;
    }
    return previous == NULL ? abort : (wcrt_terminate_handler_t)previous;
}

void __cdecl terminate(void)
{
    wcrt_terminate_handler_t handler =
        (wcrt_terminate_handler_t)__wcrt_get_thread_option(
            WCRT_THREAD_TERMINATE);
    if (handler != NULL) handler();
    __wcrt_fail_fast(WCRT_FAST_FAIL_FATAL_APP_EXIT, 3);
}

void __cdecl _register_thread_local_exe_atexit_callback(
    _tls_callback_type callback)
{
    if (__wcrt_register_exe_tls_callback(callback) != 0) terminate();
}
