/** @file wfc-dll-client.c @brief Loads and executes an explicitly supplied GNU
 * DLL. */

#include <stdio.h>
#include <string.h>

__declspec(dllimport) void *__stdcall LoadLibraryA(const char *path);
__declspec(dllimport) int __stdcall FreeLibrary(void *module);
__declspec(dllimport) void *__stdcall GetProcAddress(
    void *module, const char *name);

typedef int (__cdecl *bind_cleanup)(int *result);
typedef const char *(__cdecl *runtime_version)(void);
typedef int (__cdecl *runtime_entry)(int argc, const char *const *argv);

static int check_lifetime(const char *path)
{
    int cycle;
    for (cycle = 0; cycle < 2; ++cycle) {
        int observed = 0;
        void *module = LoadLibraryA(path);
        bind_cleanup bind;
        if (module == NULL) return 1;
        bind = (bind_cleanup)GetProcAddress(module, "wcrt_bind_dll_cleanup");
        if (bind == NULL || bind(&observed) != 0 || observed != 0) return 2;
        if (!FreeLibrary(module) || observed != 12) return 3;
    }
    return puts("WCRT GNU DLL lifecycle probe passed") < 0;
}

int main(int argc, char **argv)
{
    void *module;
    runtime_version version;
    runtime_entry entry;
    int status;
    if (argc < 2) return 90;
    if (strcmp(argv[1], "--check-lifetime") == 0) {
        if (argc != 3) return 90;
        return check_lifetime(argv[2]);
    }
    module = LoadLibraryA(argv[1]);
    if (module == NULL) return 91;
    version = (runtime_version)GetProcAddress(module, "wfc_runtime_version");
    entry = (runtime_entry)GetProcAddress(module, "wfc_entry");
    if (version == NULL || entry == NULL || version()[0] == '\0') return 92;
    status = entry(argc - 1, (const char *const *)(argv + 1));
    if (!FreeLibrary(module)) return 93;
    return status;
}
