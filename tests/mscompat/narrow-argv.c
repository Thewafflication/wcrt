/** @file narrow-argv.c @brief Checks Microsoft narrow startup arguments. */

#include <errno.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>

static int has_filename(const char *path, const char *expected)
{
    const char *base = strrchr(path, '\\');
    return strcmp(base == NULL ? path : base + 1, expected) == 0;
}

int main(int argc, char **argv)
{
    int *count = __p___argc();
    char ***values = __p___argv();
    int initial_count;
    char **initial_values;
    char **unexpanded;
    char **expanded;

    if (!count || !values || argc != 4 || argv[4] != NULL) return 1;
    initial_count = *count;
    initial_values = *values;
    if (initial_values != NULL &&
        (initial_count != argc || initial_values != argv))
        return 2;
    if (_configure_narrow_argv(_crt_argv_no_arguments) != 0 ||
        *count != initial_count || *values != initial_values) return 3;
    errno = 0;
    if (_configure_narrow_argv((_crt_argv_mode)99) != EINVAL ||
        errno != EINVAL || *count != initial_count || *values != initial_values)
        return 4;

    if (_configure_narrow_argv(_crt_argv_unexpanded_arguments) != 0 ||
        *count != argc)
        return 5;
    unexpanded = *values;
    if (__p___argc() != count || __p___argv() != values ||
        unexpanded[4] != NULL ||
        strcmp(unexpanded[1], "argument with spaces") != 0 ||
        strcmp(unexpanded[2], argv[2]) != 0 ||
        strcmp(unexpanded[3], argv[3]) != 0)
        return 6;

    if (_configure_narrow_argv(_crt_argv_expanded_arguments) != 0 ||
        *count != 5)
        return 7;
    expanded = *values;
    /* The file system controls the order of the two matching directory entries.
     */
    if (expanded[5] != NULL || strcmp(expanded[1], unexpanded[1]) != 0 ||
        strcmp(expanded[4], argv[3]) != 0 ||
        !((has_filename(expanded[2], "A.txt") &&
              has_filename(expanded[3], "b.txt")) ||
            (has_filename(expanded[2], "b.txt") &&
                has_filename(expanded[3], "A.txt"))))
        return 8;

    if (strcmp(unexpanded[2], argv[2]) != 0 ||
        _configure_narrow_argv(_crt_argv_no_arguments) != 0 ||
        *count != 5 || *values != expanded) return 9;
    if (_configure_narrow_argv(_crt_argv_unexpanded_arguments) != 0 ||
        *count != 4 || strcmp((*values)[2], argv[2]) != 0 ||
        strcmp(expanded[4], argv[3]) != 0) return 10;
    return 0;
}
