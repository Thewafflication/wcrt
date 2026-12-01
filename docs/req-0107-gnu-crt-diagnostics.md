# REQ-0107 — GNU archive diagnostics and standard streams

WCRT shall provide the selected C symbols used by the MinGW Winpthreads
archive. The declarations live in `<wcrt/gnu_crt.h>`.

- `__acrt_iob_func` returns WCRT's existing stdin, stdout and stderr objects
  for indices zero, one and two. Other indices return a null pointer.
- `__ms_vsnprintf` uses WCRT's bounded output and Microsoft length modifiers.
  It returns the required length and terminates a nonempty destination
  buffer on truncation. A zero count supports a length query. The selected
  MinGW implementation has the same length and termination contract.
  [MinGW-w64 v14 source](https://raw.githubusercontent.com/mingw-w64/mingw-w64/v14.0.0/mingw-w64-crt/stdio/vsnprintf.c)
- `_assert` emits the expression, file and unsigned line number through
  WCRT's existing assertion diagnostic and exits with status three.
- `___mb_cur_max_func` returns the maximum multibyte length for WCRT's
  current locale. This is one in the supported C locale.
- `fseeko64` and `ftello64` use WCRT's stream positioning with signed 64-bit
  offsets and results. They return failure and set `EINVAL` for a null
  stream. The Microsoft names `_fseeki64` and `_ftelli64` are also available
  from `<stdio.h>`.
- `lseek64`, `ftruncate64` and `fstat64` use signed 64-bit descriptor
  offsets and sizes. Resizing preserves the borrowed position and zero-fills
  new bytes. The `fstat64` entry point writes WCRT's fixed `_stat64` record,
  which matches the checked x64 MinGW layout.
- `strnlen` and `wcsnlen` count elements before the first terminator, up to
  the supplied capacity. They stop at the bound even if the range is
  unterminated. A zero capacity reads no elements.

TC-0107 checks stream identity, Microsoft length modifiers, zero-count and
truncation behavior, untouched memory outside the destination, and the full
unsigned line number in a fatal diagnostic. It also checks the locale result,
null stream errors, EOF reset and seeking past 8 GiB without allocating file
data. It checks descriptor status, size changes, position preservation,
zero-filled extension and rejection of a negative 64-bit truncation length
whose low word alone would be positive. The stream pointers require WCRT's
FILE ABI. The test also checks bounded narrow and wide lengths, including
unterminated inputs and a surrogate pair counted as two wide code units.
