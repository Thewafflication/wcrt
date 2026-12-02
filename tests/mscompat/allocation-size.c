/** @file allocation-size.c @brief Checks Microsoft's allocation size query. */

#include <errno.h>
#include <stdlib.h>

int main(void)
{
    void *memory;
    void *resized;
    errno = 0;
    if (_msize(NULL) != (size_t)-1 || errno != EINVAL) return 1;

    memory = malloc(17);
    if (memory == NULL) return 2;
    errno = EDOM;
    if (_msize(memory) != 17 || errno != EDOM) return 3;
    resized = realloc(memory, 12345);
    if (resized == NULL || _msize(resized) != 12345 || errno != EDOM) return 4;
    free(resized);

    memory = calloc(31, 5);
    if (memory == NULL || _msize(memory) != 155 || errno != EDOM) return 5;
    free(memory);
    memory = malloc(0);
    if (memory == NULL || _msize(memory) != 1 || errno != EDOM) return 6;
    free(memory);
    return 0;
}
