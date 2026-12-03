/**
 * @file startup_console.c
 * @brief Implements the optional Windows console process startup.
 */

#include <process.h>
#include <stdlib.h>
#include <wcrt/cpu.h>

/** @brief Application entry point supplied by a console consumer. */
int main(int argument_count, char **argument_values);

/**
 * @brief Starts a console application and terminates it normally.
 * @details This function ends the process after the application returns.
 * @note This definition must remain the first function in the startup object.
 */
void _start(void)
{
    if (wcrt_cpu_get_info() == NULL) exit(127);
    _set_app_type(_crt_console_app);
    if (_configure_narrow_argv(_crt_argv_unexpanded_arguments) != 0) exit(127);
    exit(main(*__p___argc(), *__p___argv()));
}
