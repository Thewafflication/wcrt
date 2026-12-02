/** @file gnu-wfc-runtime-bridge.cpp @brief Initializes WFC file facets outside the DLL loader. */

#include "gnu-file-locale.h"

extern "C" const char *wfc_runtime_source_version();
extern "C" int wfc_runtime_source_entry(int argc, const char *const *argv);

extern "C" __declspec(dllexport) const char *wfc_runtime_version()
{
    return wfc_runtime_source_version();
}

extern "C" __declspec(dllexport) int wfc_entry(int argc, const char *const *argv)
{
    static const bool installed = [] {
        wcrt_install_gnu_file_locale();
        return true;
    }();
    (void)installed;
    return wfc_runtime_source_entry(argc, argv);
}
