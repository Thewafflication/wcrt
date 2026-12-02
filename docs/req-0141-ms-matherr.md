# REQ-0141 Microsoft math error callback

WCRT shall expose `__setusermatherr` and the Microsoft `_exception` record.
For the supported domain, singularity and range errors in `acos`, `asin`,
`cos`, `cosh`, `exp`, `fmod`, `log`, `log10`, `sin`, `sinh`, `sqrt` and `tan`,
the installed callback shall receive the function name, type, original
arguments and Microsoft default result before `errno` is updated.
Each callback shall run without the registration lock held.

The callback can suppress the default `errno` update by returning nonzero.
The replacement result is used by `acos`, `asin`, `cosh`, `fmod`, `sinh`
and `sqrt`. Passing a null handler restores the C math defaults, including
WCRT's finite C89 range result. WCRT's GNU `exp` and `pow` adapters retain
their existing behavior.

[Microsoft math error callback record](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/matherr)
