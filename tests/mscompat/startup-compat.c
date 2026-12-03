/** @file startup-compat.c @brief Verifies CRT helper imports used by WFC. */
#include <errno.h>
#include <fcntl.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void unexpected_exit(void)
{
    _exit(90);
}

int main(void)
{
    wcrt_ms_int64 stored = -1;
    wcrt_ms_int64 clock_value;
    wchar_t destination[] = { L'x', L'x', L'x', L'!' };

    errno = EDOM;
    clock_value = _time64(&stored);
    if (clock_value <= 0 || stored != clock_value || _time64(NULL) <= 0 ||
        errno != EDOM)
        return 1;
    if (_rotl(0x81234567U, 0) != 0x81234567U ||
        _rotl(0x81234567U, 1) != 0x02468acfU ||
        _rotl(0x81234567U, 33) != 0x02468acfU ||
        _rotl(0x81234567U, -1) != 0xc091a2b3U)
        return 2;
    if (_set_fmode(_O_BINARY) != 0 || _fmode != _O_BINARY || errno != EDOM)
        return 3;
    if (_set_fmode(0) != EINVAL || _fmode != _O_BINARY || errno != EINVAL)
        return 4;
    if (_set_fmode(_O_TEXT) != 0 || _fmode != _O_TEXT) return 5;
    errno = EDOM;
    if (wcscpy_s(destination, 3, L"OK") != 0 || destination[0] != L'O' ||
        destination[1] != L'K' || destination[2] != L'\0' ||
        destination[3] != L'!' || errno != EDOM)
        return 6;
    if (wcscpy_s(destination, 3, L"too long") != ERANGE ||
        destination[0] != L'\0' || destination[3] != L'!' || errno != ERANGE)
        return 7;
    if (atexit(unexpected_exit) != 0) return 8;
    _exit(0);
    return 9;
}
