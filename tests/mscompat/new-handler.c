/** @file new-handler.c @brief Exercises Microsoft allocation failure handlers.
 */

#include <errno.h>
#include <new.h>
#include <stdlib.h>

static unsigned int calls;
static unsigned int retries;
static size_t requested_size;

static int __cdecl handler(size_t size)
{
    ++calls;
    requested_size = size;
    if (retries == 0) return 0;
    --retries;
    return -7;
}

int main(void)
{
    volatile size_t impossible = (size_t)-65536;
    char *block;

    if (_query_new_mode() != 0 || _query_new_handler() != NULL ||
        _callnewh(17) != 0)
        return 1;
    if (_set_new_handler(handler) != NULL || _query_new_handler() != handler)
        return 2;
    retries = 1;
    if (_callnewh(42) != 1 || calls != 1 || requested_size != 42 ||
        _callnewh(43) != 0 || calls != 2 || requested_size != 43) return 3;

    errno = 0;
    if (_set_new_mode(7) != -1 || errno != EINVAL || _query_new_mode() != 0)
        return 4;
    calls = 0;
    if (malloc(impossible) != NULL || calls != 0 || errno != ENOMEM) return 5;
    if (_set_new_mode(1) != 0 || _query_new_mode() != 1) return 6;
    retries = 1;
    if (malloc(impossible) != NULL || calls != 2 ||
        requested_size != impossible || errno != ENOMEM)
        return 7;

    calls = 0;
    if (calloc(impossible, 2) != NULL || calls != 0 || errno != ENOMEM)
        return 8;
    if (calloc(impossible, 1) != NULL || calls != 1 ||
        requested_size != impossible || errno != ENOMEM)
        return 9;
    block = malloc(7);
    if (block == NULL || calls != 1) return 10;
    block[0] = 'W';
    if (realloc(block, impossible) != NULL || calls != 2 ||
        requested_size != impossible || errno != ENOMEM || block[0] != 'W' ||
        _msize(block) != 7)
        return 11;
    free(block);
    if (_set_new_handler(NULL) != handler || _callnewh(5) != 0 ||
        _set_new_mode(0) != 1)
        return 12;
    return 0;
}
