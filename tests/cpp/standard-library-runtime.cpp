/** @file standard-library-runtime.cpp @brief Native x64 GNU runtime probe. */
#define _CRT_RAND_S 1
#ifdef WCRT_GNU_THREADS
#include <stdint.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#endif
#include <charconv>
#include <cmath>
#include <ctime>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

extern "C" void __main();
extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned long);

static int phase;
static thread_local int tls_value = 17;

#ifdef WCRT_GNU_THREADS
static int exit_value = 37;
static std::mutex worker_mutex;

static void *pthread_nonlocal_exit(void *)
{
    pthread_exit(&exit_value);
    return nullptr;
}

static int check_threads()
{
    std::atomic<int> observed{0};
    std::condition_variable ready;
    tls_value = 19;
    std::thread worker([&] {
        {
            std::lock_guard<std::mutex> lock(worker_mutex);
            observed = tls_value;
            tls_value = 23;
        }
        ready.notify_one();
    });
    bool signaled;
    {
        std::unique_lock<std::mutex> lock(worker_mutex);
        signaled = ready.wait_for(lock, std::chrono::seconds(5), [&] { return observed != 0; });
    }
    worker.join();
    if (!signaled || observed != 17 || tls_value != 19) return 16;
    const auto before = std::chrono::steady_clock::now();
    if (std::chrono::steady_clock::now() < before) return 17;

    pthread_t thread;
    if (pthread_create(&thread, nullptr, pthread_nonlocal_exit, nullptr) != 0) return 18;
    void *result = nullptr;
    if (pthread_join(thread, &result) != 0 || result != &exit_value) return 19;
    return 0;
}
#endif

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
    const timespec timestamp{1, 250000000L};
    if (timestamp.tv_sec != 1 || timestamp.tv_nsec != 250000000L) return 11;
    static_assert(sizeof(timestamp.tv_sec) == 8 && sizeof(timestamp.tv_nsec) == 4);
    if (std::time(nullptr) == static_cast<std::time_t>(-1)) return 12;
    const char overflow[] = "99999999999999999999";
    int parsed = 0;
    const auto conversion = std::from_chars(overflow, overflow + sizeof(overflow) - 1, parsed);
    if (conversion.ec != std::errc::result_out_of_range || parsed != 0) return 13;
    const auto error = std::make_error_code(std::errc::permission_denied);
    if (error.value() != EACCES || error != std::errc::permission_denied) return 14;
    const std::error_code access_denied{5, std::system_category()}; // ERROR_ACCESS_DENIED
    if (access_denied != std::errc::permission_denied) return 15;
#ifdef WCRT_GNU_THREADS
    const int thread_status = check_threads();
    if (thread_status) return thread_status;
#endif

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
