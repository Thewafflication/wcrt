# REQ-0112 Microsoft caller-owned local calendar conversion

`<time.h>` shall expose `_localtime64_s` and `_localtime32_s`. `localtime_s`
selects the wide entry point by default and the narrow one in the explicit
x86 `WCRT_VC6_TIME32` profile. WFC uses the wide entry point to parse dates.

Each function writes calendar fields into storage supplied by the caller.
The conversion uses the configured Windows timezone and evaluates its
daylight-saving rule for the input time. Success returns zero and preserves
`errno`. The wide input range is 0 through 32536799999 Unix seconds inclusive,
as observed in the tested UCRT. The narrow entry point takes a signed 32-bit
input. A missing pointer, out-of-range value or failed conversion returns
`EINVAL` and sets `errno`. On failure, each field of a supplied destination
is set to -1. The functions do not use the legacy calendar result buffer.

The Windows timezone is authoritative for WCRT. The Microsoft CRT's separate
`TZ` environment setting and invalid parameter handler are outside this
contract. [Microsoft `localtime_s` reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/localtime-s-localtime32-s-localtime64-s)
