# REQ-0138 Microsoft formatted output used by WFC

WCRT shall expose __stdio_common_vfprintf, __stdio_common_vsprintf,
__stdio_common_vsprintf_s and __stdio_common_vswprintf for native
WFC consumers. The entry points shall use WCRT streams and the C
locale. The stream routine shall serialize formatting with other
operations on the same stream.

The buffer routines shall support default truncation, legacy exact
buffer filling, and the standard required-length calculation.
The secure narrow routine shall clear the buffer on formatting failure,
reject percent-n, and dispatch invalid parameters with the appropriate
error. Regular Microsoft entry points shall allow percent-n only
when explicitly enabled.

The formatter shall support the Microsoft wide and narrow string
selectors, counted strings, Microsoft integer length modifiers,
and pointer width. The rounding option shall cover decimal and
hexadecimal floating output. The legacy options shall select the
decimal exponent width and special number spellings.

[Microsoft format syntax](https://learn.microsoft.com/en-us/cpp/c-runtime-library/format-specification-syntax-printf-and-wprintf-functions),
[Microsoft buffer behavior](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsnprintf-vsnprintf-vsnprintf-l-vsnwprintf-vsnwprintf-l),
and [Microsoft percent-n control](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/set-printf-count-output).
