/** @file gnu-file-locale.h @brief Selects libstdc++ facets for WCRT conversion
 * state. */

#ifndef WCRT_GNU_FILE_LOCALE_H
#define WCRT_GNU_FILE_LOCALE_H

#include <stdint.h>
#include <codecvt>
#include <locale>

inline void wcrt_install_gnu_file_locale()
{
    const std::locale bytes(
        std::locale::classic(), new std::codecvt<char, char, mbstate_t>);
    std::locale::global(
        std::locale(bytes, new std::codecvt<wchar_t, char, mbstate_t>));
}

#endif
