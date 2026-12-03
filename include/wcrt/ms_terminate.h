/** @file ms_terminate.h @brief Declares the Microsoft C termination ABI. */
#ifndef WCRT_MS_TERMINATE_H
#define WCRT_MS_TERMINATE_H

typedef void (__cdecl *wcrt_terminate_handler_t)(void);

#ifdef __cplusplus
extern "C" {
#endif

wcrt_terminate_handler_t __cdecl _get_terminate(void);
wcrt_terminate_handler_t __cdecl set_terminate(
    wcrt_terminate_handler_t handler);
void __cdecl terminate(void);

#ifdef __cplusplus
}
#endif

#endif
