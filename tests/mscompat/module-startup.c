/** @file module-startup.c @brief Exercises MSVC initializer and module exit
 * tables. */

#include <process.h>
#include <stddef.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define TEST_WINAPI __attribute__((stdcall))
#else
#define TEST_WINAPI __stdcall
#endif

__declspec(dllimport) unsigned long TEST_WINAPI WaitForSingleObject(
    void *handle, unsigned long timeout);
__declspec(dllimport) int TEST_WINAPI GetExitCodeThread(
    void *handle, unsigned long *status);
__declspec(dllimport) int TEST_WINAPI CloseHandle(void *handle);

static _onexit_table_t first_module;
static _onexit_table_t second_module;
static unsigned int order;
static unsigned int count;

static void initialize_first(void) { order = order * 10 + 1; }
static void initialize_second(void) { order = order * 10 + 2; }
static int initialize_ok(void) { initialize_first(); return 0; }
static int initialize_failure(void) { initialize_second(); return 42; }
static int record_first(void) { initialize_first(); return 9; }
static int record_second(void) { initialize_second(); return 8; }
static int count_only(void) { ++count; return 0; }

static int register_from_callback(void)
{
    order = order * 10 + 3;
    if (_register_onexit_function(&first_module, record_second) != 0) order = 0;
    return 0;
}

static unsigned int TEST_WINAPI register_many(void *argument)
{
    _onexit_table_t *table = argument;
    unsigned int index;
    for (index = 0; index < 32; ++index) {
        if (_register_onexit_function(table, count_only) != 0) return 1;
    }
    return 0;
}

int main(void)
{
    _PVFV void_initializers[] = {
        NULL, initialize_first, initialize_second, initialize_first};
    _PIFV checked_initializers[] = {
        NULL, initialize_ok, initialize_failure, initialize_ok};
    void *threads[4];
    unsigned int index;
    unsigned long status;

    _initterm(void_initializers, void_initializers + 3);
    if (order != 12) return 1;
    order = 0;
    if (_initterm_e(checked_initializers, checked_initializers + 4) != 42 ||
        order != 12) return 2;
    if (_initterm_e(checked_initializers, checked_initializers + 2) != 0 ||
        order != 121) return 3;
    order = 0;
    if (_initialize_onexit_table(NULL) != -1 ||
        _register_onexit_function(NULL, NULL) != -1 ||
        _execute_onexit_table(NULL) != -1)
        return 4;
    if (_initialize_onexit_table(&first_module) != 0 ||
        _initialize_onexit_table(&second_module) != 0) return 5;
    if (_register_onexit_function(&first_module, record_first) != 0 ||
        _register_onexit_function(&first_module, NULL) != 0 ||
        _register_onexit_function(&first_module, register_from_callback) != 0 ||
        _register_onexit_function(&second_module, record_second) != 0) return 6;
    if (_initialize_onexit_table(&first_module) != 0 ||
        _execute_onexit_table(&first_module) != 0 || order != 321) return 7;
    if (_execute_onexit_table(&first_module) != 0 || order != 321) return 8;
    if (_execute_onexit_table(&second_module) != 0 || order != 3212) return 9;

    if (_initialize_onexit_table(&first_module) != 0) return 10;
    for (index = 0; index < 4; ++index) {
        threads[index] = (void *)_beginthreadex(
            NULL, 0, register_many, &first_module, 0, NULL);
        if (threads[index] == NULL) return 11;
    }
    for (index = 0; index < 4; ++index) {
        if (WaitForSingleObject(threads[index], 5000) != 0 ||
            !GetExitCodeThread(threads[index], &status) || status != 0 ||
            !CloseHandle(threads[index])) return 12;
    }
    if (_execute_onexit_table(&first_module) != 0 || count != 128) return 13;
    return 0;
}
