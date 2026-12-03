/** @file debug_heap.c @brief Implements the Microsoft debug allocation entry
 * points. */
#include <crtdbg.h>
#include <errno.h>

#include "../../internal/stdlib.h"

static void wcrt_report_heap_issue(enum wcrt_debug_heap_issue issue,
    const void *memory, const char *file, int line)
{
    if (issue == WCRT_DEBUG_HEAP_BLOCK_TYPE) {
        _CrtDbgReport(_CRT_ASSERT, file, line, NULL,
            "Incorrect debug heap block type for %p", memory);
        return;
    }
    _CrtDbgReport(_CRT_ERROR, file, line, NULL,
        "HEAP CORRUPTION DETECTED: %s block at %p.\n",
        issue == WCRT_DEBUG_HEAP_BEFORE_BLOCK ? "before" : "after", memory);
}

static void *wcrt_debug_allocate(
    size_t size, int zeroed, int use, const char *file, int line)
{
    if (use != _NORMAL_BLOCK && use != _IGNORE_BLOCK &&
        _BLOCK_TYPE(use) != _CRT_BLOCK && _BLOCK_TYPE(use) != _CLIENT_BLOCK)
        _CrtDbgReport(_CRT_ERROR, file, line, NULL,
            "Error: memory allocation: bad memory block type.\n");
    return __wcrt_heap_allocate_debug(
        size, zeroed, use, file, line, wcrt_report_heap_issue);
}

void *__cdecl _malloc_dbg(size_t size, int use, const char *file, int line)
{
    return wcrt_debug_allocate(size, 0, use, file, line);
}

void *__cdecl _calloc_dbg(
    size_t count, size_t size, int use, const char *file, int line)
{
    if (size != 0 && count > (size_t)-1 / size) {
        errno = ENOMEM;
        return NULL;
    }
    return wcrt_debug_allocate(count * size, 1, use, file, line);
}

void __cdecl _free_dbg(void *memory, int use)
{
    __wcrt_heap_free_debug(memory, use);
}
