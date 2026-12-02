/** @file gnu-wfc-startup.cpp @brief Connects the Windows C startup to GNU WFC. */

#include <stdint.h>
#include <codecvt>
#include <locale>

extern "C" void __main();
extern int wfc_application_main(int argc, const char *const *argv);

extern "C" int wcrt_wfc_main(int argc, char **argv)
{
    __main();
    const std::locale bytes(std::locale::classic(), new std::codecvt<char, char, mbstate_t>);
    std::locale::global(std::locale(bytes, new std::codecvt<wchar_t, char, mbstate_t>));
    return wfc_application_main(argc, argv);
}
