/** @file ms_thread.h @brief Microsoft CRT settings stored per Windows thread.
 */
#ifndef WCRT_INTERNAL_MS_THREAD_H
#define WCRT_INTERNAL_MS_THREAD_H

enum wcrt_thread_option {
    WCRT_THREAD_LOCALE,
    WCRT_THREAD_INVALID_PARAMETER,
    WCRT_THREAD_TERMINATE,
    WCRT_THREAD_OPTION_COUNT
};

void *__wcrt_get_thread_option(enum wcrt_thread_option option);
int __wcrt_exchange_thread_option(
    enum wcrt_thread_option option, void *value, void **old);

#endif
