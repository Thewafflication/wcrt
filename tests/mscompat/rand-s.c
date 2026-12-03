/** @file rand-s.c @brief Checks secure random status and rand state isolation.
 */
#define _CRT_RAND_S 1
#define WCRT_MS_ERRNO 1
#include <stdlib.h>

int main(void)
{
    unsigned int value;
    unsigned int first;
    unsigned int i;
    int varied = 0;
    int expected;

    errno = 0;
    if (rand_s(NULL) != EINVAL || errno != EINVAL) return 1;

    srand(1234);
    expected = rand();
    srand(1234);
    errno = EDOM;
    if (rand_s(&first) != 0 || errno != EDOM) return 2;
    for (i = 0; i < 8; ++i) {
        if (rand_s(&value) != 0 || errno != EDOM) return 2;
        if (value != first) varied = 1;
    }
    if (rand() != expected) return 3;
    if (!varied) return 4;
    return 0;
}
