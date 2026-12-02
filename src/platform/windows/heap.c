/**
 * @file heap.c
 * @brief Implements allocation with the Windows process heap.
 */

#include <errno.h>
#include <new.h>
#include <stdlib.h>
#include "../../internal/lock.h"
#include "../../internal/stdlib.h"

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

#define WCRT_HEAP_ZERO_MEMORY 0x00000008UL

static struct wcrt_lock wcrt_new_lock;
static _PNH wcrt_new_handler;
static int wcrt_new_mode;

__declspec(dllimport) void *WCRT_WINAPI GetProcessHeap(void);
__declspec(dllimport) void *WCRT_WINAPI HeapAlloc(void *heap,
    unsigned long flags, size_t size);
__declspec(dllimport) int WCRT_WINAPI HeapFree(void *heap,
    unsigned long flags, void *memory);
__declspec(dllimport) void *WCRT_WINAPI HeapReAlloc(void *heap,
    unsigned long flags, void *memory, size_t size);
__declspec(dllimport) void *WCRT_WINAPI GetModuleHandleA(const char *name);
__declspec(dllimport) void *WCRT_WINAPI GetProcAddress(void *module, const char *name);

_PNH __cdecl _set_new_handler(_PNH handler)
{
    _PNH previous = NULL;
    if (__wcrt_lock_acquire(&wcrt_new_lock) == 0) {
        previous = wcrt_new_handler;
        wcrt_new_handler = handler;
        __wcrt_lock_release(&wcrt_new_lock);
    }
    return previous;
}

static _PNH wcrt_current_new_handler(int require_mode)
{
    _PNH handler = NULL;
    if (__wcrt_lock_acquire(&wcrt_new_lock) == 0) {
        if (!require_mode || wcrt_new_mode) handler = wcrt_new_handler;
        __wcrt_lock_release(&wcrt_new_lock);
    }
    return handler;
}

_PNH __cdecl _query_new_handler(void)
{
    return wcrt_current_new_handler(0);
}

int __cdecl _set_new_mode(int mode)
{
    int previous;
    if (mode != 0 && mode != 1) {
        errno = EINVAL;
        return -1;
    }
    if (__wcrt_lock_acquire(&wcrt_new_lock) != 0) {
        errno = ENOMEM;
        return -1;
    }
    previous = wcrt_new_mode;
    wcrt_new_mode = mode;
    __wcrt_lock_release(&wcrt_new_lock);
    return previous;
}

int __cdecl _query_new_mode(void)
{
    int mode = 0;
    if (__wcrt_lock_acquire(&wcrt_new_lock) == 0) {
        mode = wcrt_new_mode;
        __wcrt_lock_release(&wcrt_new_lock);
    }
    return mode;
}

int __cdecl _callnewh(size_t size)
{
    _PNH handler = _query_new_handler();
    return handler != NULL && handler(size) != 0;
}

static int wcrt_retry_heap_allocation(size_t size)
{
    _PNH handler = wcrt_current_new_handler(1);
    return handler != NULL && handler(size) != 0;
}

void *__wcrt_heap_allocate(size_t size, int zeroed)
{
    unsigned long flags = zeroed ? WCRT_HEAP_ZERO_MEMORY : 0;
    void *memory;
    do {
        memory = HeapAlloc(GetProcessHeap(), flags, size == 0 ? 1 : size);
    } while (memory == NULL && wcrt_retry_heap_allocation(size));
    if (memory == NULL) errno = ENOMEM;
    return memory;
}

void *__wcrt_heap_reallocate(void *memory, size_t size)
{
    void *resized;
    if (memory == NULL) {
        return __wcrt_heap_allocate(size, 0);
    }
    do {
        resized = HeapReAlloc(GetProcessHeap(), 0, memory, size == 0 ? 1 : size);
    } while (resized == NULL && wcrt_retry_heap_allocation(size));
    if (resized == NULL) errno = ENOMEM;
    return resized;
}

void __wcrt_heap_free(void *memory)
{
    if (memory != NULL) {
        HeapFree(GetProcessHeap(), 0, memory);
    }
}

size_t __cdecl _msize(void *memory)
{
    typedef size_t (WCRT_WINAPI *heap_size_function)(void *, unsigned long, const void *);
    size_t result = (size_t)-1;
    if (memory != NULL) {
        void *kernel = GetModuleHandleA("kernel32.dll");
        /* Use the loaded provider so the baseline import set stays stable. */
        heap_size_function query = kernel == NULL ? NULL :
            (heap_size_function)GetProcAddress(kernel, "HeapSize");
        if (query != NULL) result = query(GetProcessHeap(), 0, memory);
    }
    if (result == (size_t)-1) errno = EINVAL;
    return result;
}
