/**
 * @file signal.h
 * @brief Declares the Windows default signal action.
 */

#ifndef WCRT_INTERNAL_SIGNAL_H
#define WCRT_INTERNAL_SIGNAL_H

typedef void (*wcrt_signal_handler)(int);

/** @brief Gets the current disposition and consumes an installed handler. */
wcrt_signal_handler __wcrt_take_signal_handler(int signal_number);

/**
 * @brief Terminates the process for a default signal disposition.
 * @param signal_number Signal responsible for termination.
 * @note This function does not return.
 */
void __wcrt_signal_terminate(int signal_number);

#endif
