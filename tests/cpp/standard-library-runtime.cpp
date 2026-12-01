/** @file standard-library-runtime.cpp @brief Native x64 GNU runtime probe. */
#define _CRT_RAND_S 1
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

extern "C" void __main();
extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned long);

static int phase;
static thread_local int tls_value = 17;

struct lifecycle {
    lifecycle() { phase = 1; }
    ~lifecycle() { phase = 3; }
};

static lifecycle instance;

struct unwind_guard {
    int &value;
    ~unwind_guard() { value = 42; }
};

static int consume()
{
    if (phase != 1 || tls_value != 17) return 1;
    tls_value += 2;
    if (tls_value != 19) return 2;
    if (_errno() != &errno) return 3;
    *_errno() = EDOM;
    if (errno != EDOM) return 4;
    unsigned int random_value;
    if (rand_s(&random_value) != 0 || errno != EDOM) return 7;
    volatile std::double_t input = 2.5;
    if (std::fma(input, 2.0, 1.0) != 6.0) return 8;
    if (std::fmal(static_cast<long double>(input), 2.0L, 1.0L) != 6.0L) return 9;
    if (std::fpclassify(input) != FP_NORMAL || !std::signbit(-input)) return 10;

    int unwound = 0;
    try {
        unwind_guard guard{unwound};
        const std::vector<std::string> words = {"WCRT", "C++"};
        throw std::runtime_error(words.at(0) + " " + words.at(1));
    } catch (const std::exception &error) {
        if (unwound != 42 || std::string(error.what()) != "WCRT C++") return 5;
        if (dynamic_cast<const std::runtime_error *>(&error) == nullptr) return 6;
    }
    phase = 2;
    return 0;
}

static void finish()
{
    if (phase != 3) ExitProcess(91);
    if (fputs("WCRT GNU C++ runtime probe passed\n", stdout) < 0) ExitProcess(92);
}

extern "C" void wcrt_cpp_entry()
{
    if (atexit(finish) != 0) ExitProcess(90);
    __main();
    const int status = consume();
    if (status != 0) ExitProcess(static_cast<unsigned long>(status));
    exit(0);
}
