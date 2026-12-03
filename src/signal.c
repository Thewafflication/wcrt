/**
 * @file signal.c
 * @brief Implements C89 signal registration and synchronous delivery.
 */

#include <signal.h>

#include "internal/lock.h"
#include "internal/signal.h"

/** @brief Number of signal dispositions maintained by WCRT. */
#define WCRT_SIGNAL_COUNT 6

/** @brief Process-wide dispositions in signal-index order. */
static void (*wcrt_handlers[WCRT_SIGNAL_COUNT])(int);
static struct wcrt_lock wcrt_signal_lock;

/**
 * @brief Maps a public signal number to the disposition table.
 * @param signal_number Candidate public signal number.
 * @return Table index, or -1 when unsupported.
 */
static int wcrt_signal_index(int signal_number)
{
    switch (signal_number) {
    case SIGABRT:
        return 0;
    case SIGFPE:
        return 1;
    case SIGILL:
        return 2;
    case SIGINT:
        return 3;
    case SIGSEGV:
        return 4;
    case SIGTERM:
        return 5;
    default:
        return -1;
    }
}

void (*signal(int signal_number, void (*handler)(int)))(int)
{
    int index = wcrt_signal_index(signal_number);
    void (*previous)(int);

    if (index < 0 || handler == SIG_ERR ||
        __wcrt_lock_acquire(&wcrt_signal_lock) != 0) {
        return SIG_ERR;
    }
    previous = wcrt_handlers[index];
    wcrt_handlers[index] = handler;
    __wcrt_lock_release(&wcrt_signal_lock);
    return previous;
}

wcrt_signal_handler __wcrt_take_signal_handler(int signal_number)
{
    int index = wcrt_signal_index(signal_number);
    wcrt_signal_handler handler;

    if (index < 0 || __wcrt_lock_acquire(&wcrt_signal_lock) != 0) {
        return SIG_ERR;
    }
    handler = wcrt_handlers[index];
    if (handler != SIG_DFL && handler != SIG_IGN)
        wcrt_handlers[index] = SIG_DFL;
    __wcrt_lock_release(&wcrt_signal_lock);
    return handler;
}

int raise(int signal_number)
{
    wcrt_signal_handler handler = __wcrt_take_signal_handler(signal_number);
    if (handler == SIG_ERR) return 1;
    if (handler == SIG_IGN) {
        return 0;
    }
    if (handler == SIG_DFL) {
        __wcrt_signal_terminate(signal_number);
        return 1;
    }
    handler(signal_number);
    return 0;
}
