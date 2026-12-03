/**
 * @file ms-matherr.c
 * @brief Checks Microsoft math error callback dispatch.
 */

#include <errno.h>
#include <math.h>
#include <string.h>

static const char *expected_name;
static int expected_type;
static double expected_first;
static double expected_second;
static int expected_class;
static int handler_result;
static int clear_handler;
static int callback_failed;
static int calls;

static int __cdecl handle_error(struct _exception *error)
{
    ++calls;
    if (strcmp(error->name, expected_name) || error->type != expected_type ||
        error->arg1 != expected_first || error->arg2 != expected_second ||
        fpclassify(error->retval) != expected_class || errno != EINVAL ||
        sqrt(9.0) != 3.0) callback_failed = 1;
    if (clear_handler) __setusermatherr(0);
    error->retval = 42.0;
    return handler_result;
}

static void expect(const char *name, int type, double first, double second,
    int result_class)
{
    expected_name = name;
    expected_type = type;
    expected_first = first;
    expected_second = second;
    expected_class = result_class;
    calls = 0;
    errno = EINVAL;
}

int main(void)
{
    __setusermatherr(handle_error);
    expect("sqrt", _DOMAIN, -4.0, 0.0, FP_NAN);
    if (sqrt(-4.0) != 42.0 || errno != EDOM || calls != 1) return 1;

    handler_result = 1;
    expect("asin", _DOMAIN, -2.0, 0.0, FP_NAN);
    if (asin(-2.0) != 42.0 || errno != EINVAL || calls != 1) return 2;
    expect("acos", _DOMAIN, 2.0, 0.0, FP_NAN);
    if (acos(2.0) != 42.0 || errno != EINVAL || calls != 1) return 3;
    expect("fmod", _DOMAIN, 4.0, 0.0, FP_NAN);
    if (fmod(4.0, 0.0) != 42.0 || errno != EINVAL || calls != 1) return 4;

    handler_result = 0;
    expect("log", _DOMAIN, -1.0, 0.0, FP_NAN);
    if (!isnan(log(-1.0)) || errno != EDOM || calls != 1) return 5;
    expect("log10", _SING, 0.0, 0.0, FP_INFINITE);
    if (log10(0.0) != -INFINITY || errno != ERANGE || calls != 1) return 6;
    expect("exp", _OVERFLOW, 1000.0, 0.0, FP_INFINITE);
    if (exp(1000.0) != INFINITY || errno != ERANGE || calls != 1) return 7;
    expect("exp", _UNDERFLOW, -1000.0, 0.0, FP_ZERO);
    if (exp(-1000.0) != 0.0 || errno != EINVAL || calls != 1) return 8;
    expect("sinh", _OVERFLOW, -1000.0, 0.0, FP_INFINITE);
    if (sinh(-1000.0) != 42.0 || errno != ERANGE || calls != 1) return 9;
    expect("cosh", _OVERFLOW, 1000.0, 0.0, FP_INFINITE);
    if (cosh(1000.0) != 42.0 || errno != ERANGE || calls != 1) return 10;

    expect("sin", _DOMAIN, INFINITY, 0.0, FP_NAN);
    if (!isnan(sin(INFINITY)) || errno != EDOM || calls != 1) return 11;
    expect("cos", _DOMAIN, INFINITY, 0.0, FP_NAN);
    if (!isnan(cos(INFINITY)) || errno != EDOM || calls != 1) return 12;
    expect("tan", _DOMAIN, INFINITY, 0.0, FP_NAN);
    if (!isnan(tan(INFINITY)) || errno != EDOM || calls != 1) return 13;
    expect("", 0, 0.0, 0.0, 0);
    if (pow(2.0, 3.0) != 8.0 || !isnan(sqrt(NAN)) ||
        __wcrt_exp_cpp(1000.0) != INFINITY || calls != 0) return 14;

    clear_handler = 1;
    handler_result = 1;
    expect("sqrt", _DOMAIN, -4.0, 0.0, FP_NAN);
    if (sqrt(-4.0) != 42.0 || errno != EINVAL || calls != 1) return 15;
    if (sqrt(-4.0) != 0.0 || errno != EDOM || calls != 1) return 16;
    if (exp(1000.0) != HUGE_VAL || errno != ERANGE || calls != 1) return 17;
    return callback_failed ? 18 : 0;
}
