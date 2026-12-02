/** @file process.h @brief Selected Microsoft-compatible thread entry points. */
#ifndef WCRT_PROCESS_H
#define WCRT_PROCESS_H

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

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Terminates immediately with the supplied process status. */
void __cdecl _exit(int status);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
wcrt_thread_handle_t __cdecl _beginthreadex(void *security, unsigned int stack_size,
    wcrt_thread_entry_t start, void *argument, unsigned int flags,
    unsigned int *thread_id);

#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
void __cdecl _endthreadex(unsigned int status);

#ifdef __cplusplus
}
#endif

#endif
