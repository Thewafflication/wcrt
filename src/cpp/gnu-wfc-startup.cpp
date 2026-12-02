/** @file gnu-wfc-startup.cpp @brief Connects the Windows C startup to GNU WFC. */

#include "gnu-file-locale.h"

extern "C" void __main();
extern int wfc_application_main(int argc, const char *const *argv);

extern "C" int wcrt_wfc_main(int argc, char **argv)
{
    __main();
    wcrt_install_gnu_file_locale();
    return wfc_application_main(argc, argv);
}
