/** @file ms-seh.c @brief Checks Microsoft's executable exception filter. */

#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <signal.h>
#include <windows.h>

static int last_signal;
static int last_subtype;
static int calls;

static void record_signal(int signal_number)
{
    last_signal = signal_number;
    ++calls;
}

static void record_floating_signal(int signal_number, int subtype)
{
    record_signal(signal_number);
    last_subtype = subtype;
}

int main(void)
{
    static const struct {
        unsigned long code;
        int subtype;
    } floating[] = {
        {0xc000008dUL, 0x82}, {0xc000008eUL, 0x83}, {0xc000008fUL, 0x86},
        {0xc0000090UL, 0x81}, {0xc0000091UL, 0x84}, {0xc0000092UL, 0x8a},
        {0xc0000093UL, 0x85}, {0xc00002b4UL, 0x8e}, {0xc00002b5UL, 0x8d}
    };
    EXCEPTION_RECORD record = {0};
    EXCEPTION_POINTERS pointers = {&record, NULL};
    size_t index;

    if (_seh_filter_exe(0xe06d7363UL, &pointers) != EXCEPTION_CONTINUE_SEARCH ||
        _seh_filter_exe(EXCEPTION_INT_DIVIDE_BY_ZERO, &pointers) !=
            EXCEPTION_CONTINUE_SEARCH ||
        _seh_filter_exe(EXCEPTION_ACCESS_VIOLATION, &pointers) !=
            EXCEPTION_CONTINUE_SEARCH)
        return 1;
    if (signal(SIGSEGV, record_signal) != SIG_DFL) return 2;
    if (_seh_filter_exe(EXCEPTION_ACCESS_VIOLATION, &pointers) !=
            EXCEPTION_CONTINUE_EXECUTION ||
        last_signal != SIGSEGV || calls != 1 ||
        _seh_filter_exe(EXCEPTION_ACCESS_VIOLATION, &pointers) !=
            EXCEPTION_CONTINUE_SEARCH)
        return 3;
    if (signal(SIGILL, SIG_IGN) != SIG_DFL ||
        _seh_filter_exe(EXCEPTION_PRIV_INSTRUCTION, &pointers) !=
            EXCEPTION_CONTINUE_EXECUTION ||
        _seh_filter_exe(EXCEPTION_ILLEGAL_INSTRUCTION, &pointers) !=
            EXCEPTION_CONTINUE_EXECUTION ||
        signal(SIGILL, SIG_DFL) != SIG_IGN || calls != 1)
        return 4;
    for (index = 0; index < sizeof(floating) / sizeof(floating[0]); ++index) {
        record.ExceptionCode = floating[index].code;
        if (signal(SIGFPE, (void (*)(int))record_floating_signal) != SIG_DFL)
            return 5;
        if (_seh_filter_exe(floating[index].code, &pointers) !=
                EXCEPTION_CONTINUE_EXECUTION ||
            last_signal != SIGFPE || last_subtype != floating[index].subtype ||
            calls != (int)index + 2)
            return 6;
        if (_seh_filter_exe(0xc000008eUL, &pointers) !=
            EXCEPTION_CONTINUE_SEARCH)
            return 7;
    }
    return 0;
}
