# REQ-0118 Microsoft CRT helpers used by WFC

WCRT shall export `_time64`, `_exit`, `_rotl`, `_set_fmode` and `wcscpy_s` using
the Microsoft C calling convention. These entry points appear in the controlled
WFC distribution inventory.

- `_time64` returns the same time as WCRT's normal calendar clock and writes
  the full signed 64-bit timestamp when a destination is supplied.
- `_exit` immediately terminates the process with the given status and skips
  WCRT exit callbacks.
- `_rotl` rotates a 32-bit unsigned value by the low five bits of the count.
- `_set_fmode` updates the existing `_fmode` data for ANSI text and binary
  translation. Other mode values return `EINVAL` and preserve the prior mode.
- `wcscpy_s` copies the complete UTF-16 string and terminator within the
  destination capacity. A short buffer returns `ERANGE` and an invalid pointer
  returns `EINVAL`. A writable destination receives an empty string on error.
