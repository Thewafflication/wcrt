/** @file ms-failure.c @brief Checks WFC failure entry points and process exit.
 */

#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static void unexpected_signal(int number)
{
    (void)number;
    _exit(81);
}

static void unexpected_exit_callback(void)
{
    _exit(82);
}

int main(int argc, char **argv)
{
    EXCEPTION_RECORD record = {0};
    EXCEPTION_POINTERS pointers = {&record, NULL};
    static const unsigned long cases[] = {0xc0000005UL, 0xc000001dUL,
        0xc000008eUL, 0xe06d7363UL, 0x12345678UL};
    size_t index;

    if (argc != 2) return 1;
    if (strcmp(argv[1], "fatal") == 0) {
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        if (atexit(unexpected_exit_callback) != 0) return 2;
        _invoke_watson(L"condition", L"test", L"ms-failure.c", __LINE__, 0);
        return 3;
    }
    if (strcmp(argv[1], "filter") != 0 ||
        signal(SIGSEGV, unexpected_signal) == SIG_ERR ||
        signal(SIGFPE, unexpected_signal) == SIG_ERR)
        return 4;
    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        record.ExceptionCode = cases[index];
        if (_seh_filter_dll(cases[index], &pointers) !=
            EXCEPTION_CONTINUE_SEARCH)
            return 5;
    }
    return 0;
}
