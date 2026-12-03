/**
 * @file stdlib.h
 * @brief Declares Windows allocation and process backends.
 */

#ifndef WCRT_INTERNAL_STDLIB_H
#define WCRT_INTERNAL_STDLIB_H

#include <stddef.h>
#include <process.h>
#include <stdio.h>

void *__wcrt_heap_allocate(size_t size, int zeroed);
void *__wcrt_heap_reallocate(void *memory, size_t size);
void __wcrt_heap_free(void *memory);
enum wcrt_debug_heap_issue {
    WCRT_DEBUG_HEAP_BEFORE_BLOCK,
    WCRT_DEBUG_HEAP_AFTER_BLOCK,
    WCRT_DEBUG_HEAP_BLOCK_TYPE
};
typedef void (*wcrt_debug_heap_report)(enum wcrt_debug_heap_issue issue,
    const void *memory, const char *file, int line);
void *__wcrt_heap_allocate_debug(size_t size, int zeroed, int use,
    const char *file, int line, wcrt_debug_heap_report report);
void __wcrt_heap_free_debug(void *memory, int use);
void __wcrt_process_exit(unsigned int status);
int __wcrt_register_exe_tls_callback(_tls_callback_type callback);
void __wcrt_fail_fast(unsigned long reason, unsigned int fallback_status);
char *__wcrt_process_getenv(const char *name);
int __wcrt_process_system(const char *command);
FILE *__wcrt_process_popen(const char *command, const char *mode);
int __wcrt_process_pclose(FILE *stream);

#endif
