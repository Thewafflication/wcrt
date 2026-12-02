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
#ifdef WCRT_GNU_FILE_STREAMS
#include <codecvt>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <locale>
#include <regex>
#include <sstream>
#endif
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef WCRT_WFC_FRONTEND
#include "compiler/lexer.hpp"
#include "compiler/parser.hpp"
#endif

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

#ifdef WCRT_GNU_FILE_STREAMS
static int check_file_streams()
{
    const std::locale bytes(std::locale::classic(), new std::codecvt<char, char, mbstate_t>);
    std::locale::global(std::locale(bytes, new std::codecvt<wchar_t, char, mbstate_t>));
    std::ostringstream rendered;
    rendered << 42 << ":wcrt";
    const std::string text = rendered.str();
    if (!std::regex_match(text, std::regex("[0-9]+:wcrt"))) return 20;
    const char8_t filename[] = u8"wcrt-\U0001f680.txt";
    const std::filesystem::path path(filename);
    if (path.filename().u8string() != filename) return 21;
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output << text;
        const auto end = output.tellp();
        if (end != std::streampos(text.size())) return 28;
        output.seekp(std::streampos(0));
        output << text.front();
        output.seekp(end);
        output.close();
        if (!output) return 22;
    }
    std::ifstream input(path, std::ios::binary);
    if (input.get() != text.front() || input.tellg() != std::streampos(1)) return 29;
    input.seekg(std::streampos(0));
    std::string read;
    std::getline(input, read);
    input.close();
    if (read != text || std::filesystem::file_size(path) != text.size()) return 23;
    if (!std::filesystem::remove(path)) return 24;
    std::cout << "WCRT GNU C++ file stream probe passed\n";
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

#ifdef WCRT_WFC_FRONTEND
static int check_wfc_frontend()
{
    using wfc::compiler::TokenKind;
    const auto dated = wfc::compiler::tokenize("#3/14/2024#");
    if (!dated.error.empty() || dated.tokens.empty() || dated.tokens[0].kind != TokenKind::date ||
        dated.tokens[0].text != "45365") return 25;

    const auto module = wfc::compiler::parse_module(
        "Public Sub Main()\n    Dim d As Date\n    d = #3/14#\nEnd Sub\n");
    if (!module.error.empty() || module.module.procedures.size() != 1) return 26;
    if (fputs("WFC lexer and parser probe passed\n", stdout) < 0) return 27;
    return 0;
}
#endif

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
#ifdef WCRT_GNU_FILE_STREAMS
    const int file_status = check_file_streams();
    if (file_status) return file_status;
#endif
#ifdef WCRT_WFC_FRONTEND
    const int frontend_status = check_wfc_frontend();
    if (frontend_status) return frontend_status;
#endif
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
