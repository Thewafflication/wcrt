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
void __wcrt_process_exit(unsigned int status);
int __wcrt_register_exe_tls_callback(_tls_callback_type callback);
void __wcrt_fail_fast(unsigned long reason, unsigned int fallback_status);
char *__wcrt_process_getenv(const char *name);
int __wcrt_process_system(const char *command);
FILE *__wcrt_process_popen(const char *command, const char *mode);
int __wcrt_process_pclose(FILE *stream);

#endif
