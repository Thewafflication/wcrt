/** @file ms_startup.c @brief Microsoft initializer and module exit tables. */

#include <process.h>
#include <stdlib.h>
#include "internal/lock.h"

static struct wcrt_lock wcrt_onexit_lock;

void __cdecl _initterm(_PVFV *first, _PVFV *last)
{
    for (; first != last; ++first) {
        if (*first != NULL) (*first)();
    }
}

int __cdecl _initterm_e(_PIFV *first, _PIFV *last)
{
    int result;
    for (; first != last; ++first) {
        if (*first != NULL) {
            result = (*first)();
            if (result != 0) return result;
        }
    }
    return 0;
}

int __cdecl _initialize_onexit_table(_onexit_table_t *table)
{
    if (table == NULL || __wcrt_lock_acquire(&wcrt_onexit_lock) != 0) return -1;
    if (table->_first == table->_end) {
        table->_first = table->_last = table->_end = NULL;
    }
    __wcrt_lock_release(&wcrt_onexit_lock);
    return 0;
}

/* The caller holds the exit lock and the table is full. */
static int wcrt_grow_onexit_table(_onexit_table_t *table)
{
    size_t used =
        table->_first == NULL ? 0 : (size_t)(table->_last - table->_first);
    size_t max_elements = (size_t)-1 / sizeof(*table->_first);
    size_t capacity;
    _PVFV *storage;
    if (used > max_elements / 2) return -1;
    capacity = used == 0 ? 16 : used * 2;
    storage = realloc(table->_first, capacity * sizeof(*storage));
    if (storage == NULL) return -1;
    table->_first = storage;
    table->_last = storage + used;
    table->_end = storage + capacity;
    return 0;
}

int __cdecl _register_onexit_function(
    _onexit_table_t *table, _onexit_t function)
{
    int result = 0;
    if (table == NULL || __wcrt_lock_acquire(&wcrt_onexit_lock) != 0) return -1;
    if (table->_last == table->_end) result = wcrt_grow_onexit_table(table);
    if (result == 0) *table->_last++ = (_PVFV)function;
    __wcrt_lock_release(&wcrt_onexit_lock);
    return result;
}

int __cdecl _execute_onexit_table(_onexit_table_t *table)
{
    if (table == NULL || __wcrt_lock_acquire(&wcrt_onexit_lock) != 0) return -1;
    while (table->_last != table->_first) {
        _onexit_t function = (_onexit_t)*--table->_last;
        /* Pop before calling so a callback can safely register another
         * callback. */
        if (function != NULL) function();
    }
    free(table->_first);
    table->_first = table->_last = table->_end = NULL;
    __wcrt_lock_release(&wcrt_onexit_lock);
    return 0;
}
