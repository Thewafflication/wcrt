/** @file argv.c @brief Configures the Microsoft narrow process arguments. */

#define WIN32_LEAN_AND_MEAN
#include <errno.h>
#include <limits.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../../internal/lock.h"

struct wcrt_argument_vector {
    struct wcrt_argument_vector *previous;
    char **values;
    size_t count;
    size_t capacity;
};

static struct wcrt_lock wcrt_argv_lock;
static struct wcrt_argument_vector *wcrt_argument_history;
static int wcrt_argument_count;
static char **wcrt_argument_values;

int *__cdecl __p___argc(void)
{
    return &wcrt_argument_count;
}

char ***__cdecl __p___argv(void)
{
    return &wcrt_argument_values;
}

static int wcrt_argument_space(char character)
{
    return character == ' ' || character == '\t';
}

static int wcrt_argument_dbcs_pair(const char *source)
{
    unsigned char first = (unsigned char)*source;
    return first >= 0x80 && source[1] != '\0' && IsDBCSLeadByte(first);
}

static const char *wcrt_copy_argument_character(
    const char *source, char **destination)
{
    int pair = wcrt_argument_dbcs_pair(source);
    *(*destination)++ = *source++;
    if (pair) *(*destination)++ = *source++;
    return source;
}

/* In argv[0], backslashes are always literal. */
static const char *wcrt_parse_program_name(const char *source, char *output)
{
    int quoted = 0;
    while (*source != '\0' && (quoted || !wcrt_argument_space(*source))) {
        if (*source == '"') {
            quoted = !quoted;
            ++source;
        } else {
            source = wcrt_copy_argument_character(source, &output);
        }
    }
    *output = '\0';
    return source;
}

static const char *wcrt_parse_argument(const char *source, char *output)
{
    int quoted = 0;
    while (*source != '\0' && (quoted || !wcrt_argument_space(*source))) {
        size_t slashes = 0;
        while (*source == '\\') {
            ++slashes;
            ++source;
        }
        if (*source == '"') {
            size_t pairs = slashes / 2;
            while (pairs != 0) {
                *output++ = '\\';
                --pairs;
            }
            if (slashes % 2 != 0) {
                *output++ = '"';
            } else if (quoted && source[1] == '"') {
                *output++ = '"';
                ++source;
            } else {
                quoted = !quoted;
            }
            ++source;
        } else {
            while (slashes != 0) {
                *output++ = '\\';
                --slashes;
            }
            if (*source != '\0' && (quoted || !wcrt_argument_space(*source))) {
                source = wcrt_copy_argument_character(source, &output);
            }
        }
    }
    *output = '\0';
    return source;
}

static int wcrt_add_argument(struct wcrt_argument_vector *vector,
    const char *prefix, size_t prefix_length, const char *name)
{
    size_t name_length = strlen(name) + 1;
    size_t limit = (size_t)-1 / sizeof(*vector->values);
    char *value;
    if (vector->count == INT_MAX || prefix_length > (size_t)-1 - name_length) {
        return ENOMEM;
    }
    if (vector->count + 1 >= vector->capacity) {
        size_t capacity = vector->capacity == 0 ? 8 : vector->capacity * 2;
        char **values;
        if (capacity > limit) return ENOMEM;
        values = realloc(vector->values, capacity * sizeof(*values));
        if (values == NULL) return ENOMEM;
        vector->values = values;
        vector->capacity = capacity;
    }
    value = malloc(prefix_length + name_length);
    if (value == NULL) return ENOMEM;
    if (prefix_length != 0) memcpy(value, prefix, prefix_length);
    memcpy(value + prefix_length, name, name_length);
    vector->values[vector->count++] = value;
    vector->values[vector->count] = NULL;
    return 0;
}

static int wcrt_expand_argument(
    struct wcrt_argument_vector *vector, const char *argument)
{
    const char *cursor = argument;
    const char *prefix_end = argument;
    WIN32_FIND_DATAA data;
    HANDLE search;
    int error = 0;

    while (*cursor != '\0' && *cursor != '*' && *cursor != '?') {
        if (wcrt_argument_dbcs_pair(cursor)) {
            cursor += 2;
            continue;
        }
        if (*cursor == '\\' || *cursor == '/' || *cursor == ':')
            prefix_end = cursor + 1;
        ++cursor;
    }
    if (*cursor == '\0' || (prefix_end > argument && prefix_end[-1] == ':' &&
                               prefix_end != argument + 2)) {
        return wcrt_add_argument(vector, NULL, 0, argument);
    }
    search = FindFirstFileA(argument, &data);
    if (search == INVALID_HANDLE_VALUE)
        return wcrt_add_argument(vector, NULL, 0, argument);
    do {
        const char *name = data.cFileName;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        error = wcrt_add_argument(
            vector, argument, (size_t)(prefix_end - argument), name);
    } while (error == 0 && FindNextFileA(search, &data));
    FindClose(search);
    return error;
}

static int wcrt_collect_arguments(
    struct wcrt_argument_vector *vector, int expand)
{
    const char *source = GetCommandLineA();
    char *argument;
    int error;

    if (source == NULL || *source == '\0') {
        char program[MAX_PATH + 1] = {0};
        GetModuleFileNameA(NULL, program, MAX_PATH);
        return wcrt_add_argument(vector, NULL, 0, program);
    }
    argument = malloc(strlen(source) + 1);
    if (argument == NULL) return ENOMEM;
    source = wcrt_parse_program_name(source, argument);
    error = expand ? wcrt_expand_argument(vector, argument) :
        wcrt_add_argument(vector, NULL, 0, argument);
    while (error == 0 && *source != '\0') {
        while (wcrt_argument_space(*source)) ++source;
        if (*source == '\0') break;
        source = wcrt_parse_argument(source, argument);
        error = expand ? wcrt_expand_argument(vector, argument) :
            wcrt_add_argument(vector, NULL, 0, argument);
    }
    free(argument);
    return error;
}

errno_t __cdecl _configure_narrow_argv(_crt_argv_mode mode)
{
    struct wcrt_argument_vector *vector;
    int error;
    if (mode == _crt_argv_no_arguments) return 0;
    if (mode != _crt_argv_unexpanded_arguments &&
        mode != _crt_argv_expanded_arguments) {
        errno = EINVAL;
        return EINVAL;
    }
    vector = calloc(1, sizeof(*vector));
    if (vector == NULL) return ENOMEM;
    error =
        wcrt_collect_arguments(vector, mode == _crt_argv_expanded_arguments);
    if (error == 0 && vector->values == NULL) {
        vector->values = calloc(1, sizeof(*vector->values));
        if (vector->values == NULL) error = ENOMEM;
    }
    if (error == 0 && __wcrt_lock_acquire(&wcrt_argv_lock) == 0) {
        /* Published vectors remain valid when another module configures argv.
         */
        vector->previous = wcrt_argument_history;
        wcrt_argument_history = vector;
        wcrt_argument_count = (int)vector->count;
        wcrt_argument_values = vector->values;
        __wcrt_lock_release(&wcrt_argv_lock);
        return 0;
    }
    while (vector->count != 0) free(vector->values[--vector->count]);
    free(vector->values);
    free(vector);
    errno = error == 0 ? ENOMEM : error;
    return errno;
}
