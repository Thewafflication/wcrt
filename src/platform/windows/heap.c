/**
 * @file heap.c
 * @brief Implements allocation with the Windows process heap.
 */

#include <crtdbg.h>
#include <errno.h>
#include <new.h>
#include <stdlib.h>
#include <string.h>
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

#define WCRT_DEBUG_BUCKETS 64U
#define WCRT_DEBUG_GUARD_SIZE 4U
#define WCRT_DEBUG_GUARD_BYTE 0xfd

struct wcrt_debug_block {
    struct wcrt_debug_block *next;
    size_t size;
    const char *file;
    wcrt_debug_heap_report report;
    int line;
    int use;
};

/* Round up the metadata and leading guard together so a debug allocation
 * keeps the alignment supplied by the Windows heap. */
#define WCRT_DEBUG_PREFIX                                                      \
    ((sizeof(struct wcrt_debug_block) + WCRT_DEBUG_GUARD_SIZE + 15U) &         \
        ~(size_t)15U)
static struct wcrt_lock wcrt_debug_heap_lock;
static struct wcrt_debug_block *wcrt_debug_blocks[WCRT_DEBUG_BUCKETS];

__declspec(dllimport) void *WCRT_WINAPI GetProcessHeap(void);
__declspec(dllimport) void *WCRT_WINAPI HeapAlloc(void *heap,
    unsigned long flags, size_t size);
__declspec(dllimport) int WCRT_WINAPI HeapFree(void *heap,
    unsigned long flags, void *memory);
__declspec(dllimport) void *WCRT_WINAPI HeapReAlloc(void *heap,
    unsigned long flags, void *memory, size_t size);
__declspec(dllimport) void *WCRT_WINAPI GetModuleHandleA(const char *name);
__declspec(dllimport) void *WCRT_WINAPI GetProcAddress(
    void *module, const char *name);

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

static void *wcrt_allocate_heap_block(size_t size, int zeroed, size_t request)
{
    unsigned long flags = zeroed ? WCRT_HEAP_ZERO_MEMORY : 0;
    void *memory;
    do {
        memory = HeapAlloc(GetProcessHeap(), flags, size == 0 ? 1 : size);
    } while (memory == NULL && wcrt_retry_heap_allocation(request));
    if (memory == NULL) errno = ENOMEM;
    return memory;
}

void *__wcrt_heap_allocate(size_t size, int zeroed)
{
    return wcrt_allocate_heap_block(size, zeroed, size);
}

static unsigned char *wcrt_debug_payload(struct wcrt_debug_block *block)
{
    return (unsigned char *)block + WCRT_DEBUG_PREFIX;
}

static unsigned int wcrt_debug_bucket(const void *memory)
{
    uintptr_t address = (uintptr_t)memory;
    return (unsigned int)((address >> 4) ^ (address >> 10)) &
           (WCRT_DEBUG_BUCKETS - 1U);
}

static struct wcrt_debug_block *wcrt_find_debug_block(
    const void *memory, int remove)
{
    struct wcrt_debug_block *found = NULL;
    if (__wcrt_lock_acquire(&wcrt_debug_heap_lock) == 0) {
        struct wcrt_debug_block **link =
            &wcrt_debug_blocks[wcrt_debug_bucket(memory)];
        while (*link && wcrt_debug_payload(*link) != memory)
            link = &(*link)->next;
        found = *link;
        if (remove && found) *link = found->next;
        __wcrt_lock_release(&wcrt_debug_heap_lock);
    }
    return found;
}

void *__wcrt_heap_allocate_debug(size_t size, int zeroed, int use,
    const char *file, int line, wcrt_debug_heap_report report)
{
    struct wcrt_debug_block *block;
    unsigned char *payload;
    unsigned int bucket;
    if (size > (size_t)-1 - WCRT_DEBUG_PREFIX - WCRT_DEBUG_GUARD_SIZE) {
        errno = ENOMEM;
        return NULL;
    }
    block = wcrt_allocate_heap_block(
        WCRT_DEBUG_PREFIX + size + WCRT_DEBUG_GUARD_SIZE, 0, size);
    if (!block) return NULL;
    block->size = size;
    block->file = file;
    block->report = report;
    block->line = line;
    block->use = use;
    payload = wcrt_debug_payload(block);
    memset(payload - WCRT_DEBUG_GUARD_SIZE, WCRT_DEBUG_GUARD_BYTE,
        WCRT_DEBUG_GUARD_SIZE);
    memset(payload, zeroed ? 0 : 0xcd, size);
    memset(payload + size, WCRT_DEBUG_GUARD_BYTE, WCRT_DEBUG_GUARD_SIZE);

    if (__wcrt_lock_acquire(&wcrt_debug_heap_lock) != 0) {
        HeapFree(GetProcessHeap(), 0, block);
        errno = ENOMEM;
        return NULL;
    }
    bucket = wcrt_debug_bucket(payload);
    block->next = wcrt_debug_blocks[bucket];
    wcrt_debug_blocks[bucket] = block;
    __wcrt_lock_release(&wcrt_debug_heap_lock);
    return payload;
}

static int wcrt_debug_guard_intact(const unsigned char *bytes)
{
    unsigned int index;
    for (index = 0; index < WCRT_DEBUG_GUARD_SIZE; ++index) {
        if (bytes[index] != WCRT_DEBUG_GUARD_BYTE) return 0;
    }
    return 1;
}

void __wcrt_heap_free_debug(void *memory, int use)
{
    struct wcrt_debug_block *block;
    unsigned char *payload;
    if (memory == NULL) return;
    block = wcrt_find_debug_block(memory, 1);
    if (!block) {
        HeapFree(GetProcessHeap(), 0, memory);
        return;
    }
    payload = wcrt_debug_payload(block);
    if (!wcrt_debug_guard_intact(payload - WCRT_DEBUG_GUARD_SIZE))
        block->report(
            WCRT_DEBUG_HEAP_BEFORE_BLOCK, memory, block->file, block->line);
    if (!wcrt_debug_guard_intact(payload + block->size))
        block->report(
            WCRT_DEBUG_HEAP_AFTER_BLOCK, memory, block->file, block->line);
    if (use != _UNKNOWN_BLOCK && block->use != _IGNORE_BLOCK &&
        block->use != use &&
        !(_BLOCK_TYPE(block->use) == _CRT_BLOCK && use == _NORMAL_BLOCK))
        block->report(
            WCRT_DEBUG_HEAP_BLOCK_TYPE, memory, block->file, block->line);
    memset(payload, 0xdd, block->size);
    HeapFree(GetProcessHeap(), 0, block);
}

void *__wcrt_heap_reallocate(void *memory, size_t size)
{
    struct wcrt_debug_block *block;
    void *resized;
    if (memory == NULL) {
        return __wcrt_heap_allocate(size, 0);
    }
    block = wcrt_find_debug_block(memory, 0);
    if (block) {
        resized = __wcrt_heap_allocate_debug(size, 0, block->use,
            block->file, block->line, block->report);
        if (resized) {
            memcpy(resized, memory, size < block->size ? size : block->size);
            __wcrt_heap_free_debug(memory, _UNKNOWN_BLOCK);
        }
        return resized;
    }
    do {
        resized =
            HeapReAlloc(GetProcessHeap(), 0, memory, size == 0 ? 1 : size);
    } while (resized == NULL && wcrt_retry_heap_allocation(size));
    if (resized == NULL) errno = ENOMEM;
    return resized;
}

void __wcrt_heap_free(void *memory)
{
    __wcrt_heap_free_debug(memory, _UNKNOWN_BLOCK);
}

size_t __cdecl _msize(void *memory)
{
    typedef size_t(WCRT_WINAPI * heap_size_function)(
        void *, unsigned long, const void *);
    size_t result = (size_t)-1;
    if (memory != NULL) {
        struct wcrt_debug_block *block = wcrt_find_debug_block(memory, 0);
        void *kernel;
        heap_size_function query;
        if (block) return block->size;
        /* Use the loaded provider so the baseline import set stays stable. */
        kernel = GetModuleHandleA("kernel32.dll");
        query = kernel == NULL ? NULL :
            (heap_size_function)GetProcAddress(kernel, "HeapSize");
        if (query != NULL) result = query(GetProcessHeap(), 0, memory);
    }
    if (result == (size_t)-1) errno = EINVAL;
    return result;
}
