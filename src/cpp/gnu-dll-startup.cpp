/** @file gnu-dll-startup.cpp @brief Provides module-owned GNU constructors and exit callbacks. */

#include <stdlib.h>

extern "C" {
void __main();
__declspec(dllimport) void __stdcall InitializeCriticalSection(void *section);
__declspec(dllimport) void __stdcall EnterCriticalSection(void *section);
__declspec(dllimport) void __stdcall LeaveCriticalSection(void *section);
__declspec(dllimport) void __stdcall DeleteCriticalSection(void *section);
#if defined(WCRT_GNU_USER_DLLMAIN)
int __stdcall DllMain(void *module, unsigned long reason, void *reserved);
#endif
}

namespace {

struct callback {
    void (*function)();
    callback *next;
};

constexpr unsigned long process_detach = 0;
constexpr unsigned long process_attach = 1;
callback *pending;
void *guard[8];

}

extern "C" int __wrap_atexit(void (*function)())
{
    if (function == nullptr) return -1;
    auto *entry = static_cast<callback *>(malloc(sizeof(callback)));
    if (entry == nullptr) return -1;
    entry->function = function;
    EnterCriticalSection(guard);
    entry->next = pending;
    pending = entry;
    LeaveCriticalSection(guard);
    return 0;
}

extern "C" int __stdcall wcrt_cpp_dll_entry(void *module, unsigned long reason, void *reserved)
{
    if (reason == process_attach) {
        InitializeCriticalSection(guard);
        __main();
    }
#if defined(WCRT_GNU_USER_DLLMAIN)
    const int status = DllMain(module, reason, reserved);
#else
    (void)module;
    const int status = 1;
#endif
    if (reason == process_detach && reserved == nullptr) {
        // Explicit unload requires the caller to finish all calls into the DLL.
        while (pending != nullptr) {
            callback *entry = pending;
            pending = entry->next;
            void (*function)() = entry->function;
            free(entry);
            function();
        }
        DeleteCriticalSection(guard);
    }
    return status;
}
