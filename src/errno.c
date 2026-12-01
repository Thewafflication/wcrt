/**
 * @file errno.c
 * @brief Defines process-global storage for the C89 error indicator.
 */

#define WCRT_MS_ERRNO 1
#include <errno.h>
#include <stddef.h>

/** @brief Process-global error indicator used by the C89-only runtime. */
int wcrt_errno;

int *_errno(void)
{
    return &wcrt_errno;
}

errno_t _get_errno(int *value)
{
    if (value == NULL) {
        errno = EINVAL;
        return EINVAL;
    }
    *value = errno;
    return 0;
}

errno_t _set_errno(int value)
{
    errno = value;
    return 0;
}
