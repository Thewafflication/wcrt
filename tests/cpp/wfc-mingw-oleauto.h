/**
 * @file wfc-mingw-oleauto.h
 * @brief Declares Windows Automation types for GCC.
 */

#ifndef WCRT_TEST_WFC_MINGW_OLEAUTO_H
#define WCRT_TEST_WFC_MINGW_OLEAUTO_H

#include <windows.h>
#include <oleauto.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MinGW's oleaut32 import library exposes these even when its header omits
 * them. */
WINOLEAUTAPI RegisterTypeLibForUser(
    ITypeLib *library, OLECHAR *path, OLECHAR *help_directory);
WINOLEAUTAPI UnRegisterTypeLibForUser(
    REFGUID library, WORD major, WORD minor, LCID locale, SYSKIND system);

#ifdef __cplusplus
}
#endif

#endif
