/** @file gnu-dll-lifetime.cpp @brief Exercises construction and cleanup in a GNU DLL. */

#include <stdexcept>
#include <stdlib.h>
#include <string>
#include <vector>

static int *observed;
static int phase;
static thread_local int tls_value = 17;

struct lifetime {
    lifetime() { phase = 7; }
    ~lifetime() { if (observed != nullptr) *observed = *observed * 10 + 2; }
};

static lifetime instance;

static void finish()
{
    if (observed != nullptr) *observed = *observed * 10 + 1;
}

extern "C" __declspec(dllexport) int wcrt_bind_dll_cleanup(int *result)
{
    if (phase != 7 || tls_value != 17) return 1;
    observed = result;
    tls_value = 23;
    try {
        const std::vector<std::string> words{"WCRT", "DLL"};
        throw std::runtime_error(words.at(0) + " " + words.at(1));
    } catch (const std::runtime_error &error) {
        if (error.what() != std::string("WCRT DLL")) return 2;
    }
    return atexit(finish);
}
