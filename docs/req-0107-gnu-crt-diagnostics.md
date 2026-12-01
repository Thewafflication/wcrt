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

TC-0107 checks stream identity, Microsoft length modifiers, zero-count and
truncation behavior, untouched memory outside the destination, and the full
unsigned line number in a fatal diagnostic. The stream pointers require
WCRT's FILE ABI.
