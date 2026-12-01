# REQ-0104 — Secure random integer

WCRT exports `rand_s` for WFC's GNU C++ runtime dependencies. Define
`_CRT_RAND_S` before including `<stdlib.h>` for its C declaration.

On success, `rand_s` writes a system-generated unsigned integer and returns
zero. It preserves WCRT's error indicator and the `rand`/`srand` sequence.
A null argument returns `EINVAL` and sets `errno` to `EINVAL`. If the provider
is unavailable or fails, the function writes zero and returns and sets `EIO`.

WCRT loads the provider from the Windows system directory and resolves
`SystemFunction036` at runtime. A system lacking this export, including the
Windows 2000 baseline, takes the provider failure path. The Windows 2000 import
gate covers the base loader APIs. See the [Microsoft rand_s contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/rand-s?view=msvc-170)
and the [Windows provider documentation](https://learn.microsoft.com/en-us/windows/win32/api/ntsecapi/nf-ntsecapi-rtlgenrandom).

TC-0104 checks invalid input, successful calls, preservation of the error
indicator and isolation from the `rand` sequence on provider-capable systems.
