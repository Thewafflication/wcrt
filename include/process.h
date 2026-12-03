/** @file process.h @brief Selected Microsoft-compatible process and startup
 * entry points. */
#ifndef WCRT_PROCESS_H
#define WCRT_PROCESS_H

#include <errno.h>

#ifndef _CRT_ONEXIT_T_DEFINED
#define _CRT_ONEXIT_T_DEFINED
typedef int (__cdecl *_onexit_t)(void);
#endif

typedef void (__cdecl *_PVFV)(void);
typedef int (__cdecl *_PIFV)(void);
typedef enum _crt_argv_mode {
    _crt_argv_no_arguments = 0,
    _crt_argv_unexpanded_arguments = 1,
    _crt_argv_expanded_arguments = 2
} _crt_argv_mode;
typedef enum _crt_app_type {
    _crt_unknown_app,
    _crt_console_app,
    _crt_gui_app
} _crt_app_type;
typedef struct _onexit_table_t {
    _PVFV *_first;
    _PVFV *_last;
    _PVFV *_end;
} _onexit_table_t;

#if defined(_MSC_VER) && _MSC_VER <= 1200 && defined(_M_IX86)
typedef unsigned int wcrt_thread_handle_t;
#elif defined(__UINTPTR_TYPE__)
typedef __UINTPTR_TYPE__ wcrt_thread_handle_t;
#elif defined(_WIN64)
typedef unsigned __int64 wcrt_thread_handle_t;
#else
typedef unsigned int wcrt_thread_handle_t;
#endif

#if defined(__TINYC__) || defined(__GNUC__)
typedef unsigned int (__attribute__((stdcall)) *wcrt_thread_entry_t)(
    void *argument);
#else
typedef unsigned int (__stdcall *wcrt_thread_entry_t)(void *argument);
#endif

#if defined(_WIN64)
typedef void (*_tls_callback_type)(
    void *module, unsigned long reason, void *reserved);
#elif defined(__TINYC__) || defined(__GNUC__)
typedef void (__attribute__((stdcall)) *_tls_callback_type)(
    void *module, unsigned long reason, void *reserved);
#else
typedef void (__stdcall *_tls_callback_type)(
    void *module, unsigned long reason, void *reserved);
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Terminates immediately with the supplied process status. */
void __cdecl _exit(int status);
/** @brief Runs normal process callbacks and returns. */
void __cdecl _cexit(void);
/** @brief Starts minimal process cleanup and returns. */
void __cdecl _c_exit(void);
/** @brief Configures the process's narrow argument count and vector. */
errno_t __cdecl _configure_narrow_argv(_crt_argv_mode mode);
void __cdecl _set_app_type(_crt_app_type type);
_crt_app_type __cdecl _query_app_type(void);
void __cdecl _register_thread_local_exe_atexit_callback(
    _tls_callback_type callback);
struct _EXCEPTION_POINTERS;
/** @brief Returns the C runtime's DLL startup exception disposition. */
int __cdecl _seh_filter_dll(
    unsigned long code, struct _EXCEPTION_POINTERS *exception);
/** @brief Dispatches application exceptions through the C signal table. */
int __cdecl _seh_filter_exe(
    unsigned long code, struct _EXCEPTION_POINTERS *exception);
/** @brief Registers a callback for normal process termination. */
int __cdecl _crt_atexit(_PVFV function);
/** @brief Registers a callback for quick process termination. */
int __cdecl _crt_at_quick_exit(_PVFV function);

/** @brief Runs the non-null functions in a half-open initializer range. */
void __cdecl _initterm(_PVFV *first, _PVFV *last);
/** @brief Stops an initializer range at the first nonzero result. */
int __cdecl _initterm_e(_PIFV *first, _PIFV *last);

/** @brief Prepares a zero-initialized or drained module exit table. */
int __cdecl _initialize_onexit_table(_onexit_table_t *table);
/** @brief Appends a callback to the specified module exit table. */
int __cdecl _register_onexit_function(
    _onexit_table_t *table, _onexit_t function);
/** @brief Runs and clears the specified module exit table in reverse order. */
int __cdecl _execute_onexit_table(_onexit_table_t *table);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
wcrt_thread_handle_t __cdecl _beginthreadex(void *security,
    unsigned int stack_size, wcrt_thread_entry_t start, void *argument,
    unsigned int flags, unsigned int *thread_id);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
void __cdecl _endthreadex(unsigned int status);

#ifdef __cplusplus
}
#endif

#endif
