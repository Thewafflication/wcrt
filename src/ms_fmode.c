/** @file ms_fmode.c @brief Defines default file-translation mode storage. */
#include <stdlib.h>
#include <fcntl.h>

/** @brief Addressable process default, initialized to legacy text mode. */
int _fmode = _O_TEXT;

errno_t __cdecl _set_fmode(int mode)
{
    if (mode != _O_TEXT && mode != _O_BINARY) return errno = EINVAL;
    _fmode = mode;
    return 0;
}
