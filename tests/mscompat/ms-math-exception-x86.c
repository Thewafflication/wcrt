/** @file ms-math-exception-x86.c @brief Exercises the x86 exception ABI. */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define WINCALL __attribute__((stdcall))

double __cdecl _except1(unsigned int flags, int operation, double argument,
    double result, unsigned int control);
__declspec(dllimport) void *WINCALL GetModuleHandleA(const char *name);
__declspec(dllimport) void *WINCALL GetProcAddress(void *module,
    const char *name);

struct exception_record {
    unsigned long code, flags;
    void *nested, *address;
    unsigned long count;
    uintptr_t arguments[15];
};

struct exception_pointers {
    struct exception_record *record;
    void *context;
};

typedef long (WINCALL *trap_handler)(struct exception_pointers *);
typedef void *(WINCALL *add_handler)(unsigned long, trap_handler);
typedef unsigned long (WINCALL *remove_handler)(void *);

union double_shape { double value; unsigned long long bits; };
static int math_calls;
static int trap_calls;
static int trap_error;

static int __cdecl math_handler(struct _exception *error)
{
    if (error->type == _OVERFLOW && !strcmp(error->name, "exp") &&
        error->arg1 == 3.0 && error->arg2 == 0.0 && _dclass(error->retval) == 1)
        ++math_calls;
    error->retval = 42.0;
    return 1;
}

static long WINCALL capture_trap(struct exception_pointers *exception)
{
    struct exception_record *event = exception->record;
    unsigned char *ieee;
    unsigned int words[4];
    double argument, proposed;
    const double replacement = 84.0;
    if (event->code != 0xc0000091UL) return 0;
    ++trap_calls;
    if (event->flags || event->count != 1 || !event->arguments[0]) {
        trap_error = 1;
        return -1;
    }
    ieee = (unsigned char *)event->arguments[0];
    memcpy(words, ieee, sizeof(words));
    memcpy(&argument, ieee + 16, sizeof(argument));
    memcpy(&proposed, ieee + 80, sizeof(proposed));
    if (((uintptr_t)ieee & 15U) || words[0] != ((20U << 5) | (1U << 2)) ||
        words[1] != 5 || words[2] != 4 || words[3] != 1 ||
        argument != 3.0 || proposed != -1.5 || ieee[32] != 3 || ieee[96] != 3)
        trap_error = 1;
    memcpy(ieee + 80, &replacement, sizeof(replacement));
    return -1;
}

static int check_masked(void)
{
    const unsigned short initial = 0x027fU;
    unsigned short control;
    union double_shape scaled = {0};
    union double_shape result;

    feclearexcept(FE_ALL_EXCEPT);
    errno = 0;
    result.value = _except1(1, 20, 3.0, 1.5, initial | 0x400U);
    __asm__ volatile ("fnstcw %0\n\tfldcw %1" : "=m" (control) : "m" (initial));
    if (result.bits != 0x7fefffffffffffffULL || errno != ERANGE ||
        control != 0x067fU || fetestexcept(FE_ALL_EXCEPT) !=
        (FE_OVERFLOW | FE_INEXACT)) return 1;

    feclearexcept(FE_ALL_EXCEPT);
    scaled.bits = 0x5cd0000000000000ULL;
    errno = EINVAL;
    result.value = _except1(2, 20, 3.0, scaled.value, initial);
    if (result.bits != 1 || errno != EINVAL || fetestexcept(FE_UNDERFLOW))
        return 2;

    __setusermatherr(math_handler);
    result.value = _except1(1, 20, 3.0, -1.5, initial);
    __setusermatherr(NULL);
    if (result.value != 42.0 || errno != EINVAL || math_calls != 1) return 3;
    return 0;
}

int main(void)
{
    void *kernel = GetModuleHandleA("kernel32.dll");
    add_handler add = (add_handler)GetProcAddress(kernel,
        "AddVectoredExceptionHandler");
    remove_handler remove = (remove_handler)GetProcAddress(kernel,
        "RemoveVectoredExceptionHandler");
    unsigned short original;
    const unsigned short default_control = 0x027fU;
    double result;
    int status;
    void *handler;
    if (!add || !remove) return 5;
    handler = add(1, capture_trap);
    if (!handler) return 6;
    __asm__ volatile ("fnstcw %0" : "=m" (original));
    __asm__ volatile ("fldcw %0" : : "m" (default_control));
    status = check_masked();
    feclearexcept(FE_ALL_EXCEPT);
    if (!status) {
        result = _except1(17, 20, 3.0, -1.5, default_control & ~8U);
        __asm__ volatile ("fnclex\n\tfldcw %0" : : "m" (default_control));
        if (result != 84.0 || errno != ERANGE || trap_calls != 1 || trap_error)
            status = 7;
    }
    __asm__ volatile ("fldcw %0" : : "m" (original));
    remove(handler);
    return status;
}
