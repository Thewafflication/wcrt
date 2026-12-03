/** @file ms_thread.c @brief Implements thread-local Microsoft CRT settings. */

#define WIN32_LEAN_AND_MEAN
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <windows.h>

#include "../../internal/lock.h"
#include "../../internal/ms_thread.h"

#define WCRT_NO_TLS_SLOT ((DWORD)-1)

static DWORD wcrt_option_slots[WCRT_THREAD_OPTION_COUNT] = {
    WCRT_NO_TLS_SLOT, WCRT_NO_TLS_SLOT, WCRT_NO_TLS_SLOT
};
static struct wcrt_lock wcrt_option_lock;
static char wcrt_private_locale;

static int wcrt_option_slot(
    enum wcrt_thread_option option, int allocate, DWORD *index)
{
    if (__wcrt_lock_acquire(&wcrt_option_lock) != 0) return -1;
    if (allocate && wcrt_option_slots[option] == WCRT_NO_TLS_SLOT) {
        wcrt_option_slots[option] = TlsAlloc();
    }
    *index = wcrt_option_slots[option];
    __wcrt_lock_release(&wcrt_option_lock);
    return allocate && *index == WCRT_NO_TLS_SLOT ? -1 : 0;
}

void *__wcrt_get_thread_option(enum wcrt_thread_option option)
{
    DWORD saved = GetLastError();
    DWORD index;
    void *value = NULL;
    if (wcrt_option_slot(option, 0, &index) == 0 && index != WCRT_NO_TLS_SLOT) {
        value = TlsGetValue(index);
    }
    SetLastError(saved);
    return value;
}

int __wcrt_exchange_thread_option(
    enum wcrt_thread_option option, void *value, void **old)
{
    DWORD saved = GetLastError();
    DWORD index;
    int result = wcrt_option_slot(option, value != NULL, &index);
    *old = NULL;
    if (result == 0 && index != WCRT_NO_TLS_SLOT) {
        *old = TlsGetValue(index);
        if (!TlsSetValue(index, value)) result = -1;
    }
    SetLastError(saved);
    return result;
}

int __cdecl _configthreadlocale(int mode)
{
    void *previous;
    /* The internal startup selector -1 affects locale synchronization.
     * WCRT has only the C locale, so there is no locale data to synchronize. */
    if (mode == 0 || mode == -1) {
        previous = __wcrt_get_thread_option(WCRT_THREAD_LOCALE);
    } else if (mode == _ENABLE_PER_THREAD_LOCALE ||
               mode == _DISABLE_PER_THREAD_LOCALE) {
        void *value =
            mode == _ENABLE_PER_THREAD_LOCALE ? &wcrt_private_locale : NULL;
        if (__wcrt_exchange_thread_option(
                WCRT_THREAD_LOCALE, value, &previous) != 0) {
            errno = ENOMEM;
            return -1;
        }
    } else {
        errno = EINVAL;
        _invalid_parameter_noinfo();
        return -1;
    }
    return previous == NULL ? _DISABLE_PER_THREAD_LOCALE
                            : _ENABLE_PER_THREAD_LOCALE;
}

#if defined(WCRT_DLL_ENTRY)
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    if (reason == DLL_PROCESS_DETACH && reserved == NULL) {
        unsigned int option;
        for (option = 0; option < WCRT_THREAD_OPTION_COUNT; ++option) {
            if (wcrt_option_slots[option] != WCRT_NO_TLS_SLOT) {
                TlsFree(wcrt_option_slots[option]);
            }
        }
    }
    return TRUE;
}
#endif
