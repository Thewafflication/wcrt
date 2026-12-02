# REQ-0115 Microsoft narrow environment vector

WCRT shall expose `_environ` through `__p__environ` in `<stdlib.h>` and
export both `_initialize_narrow_environment` and `_get_initial_narrow_environment`.
WFC uses the vector for the numeric form of the Visual Basic `Environ` function.

On the first successful initialization, WCRT shall capture the Windows
environment as a null-terminated vector of `name=value` strings in the active
ANSI code page. The vector omits Windows per-drive current-directory entries.
Concurrent initializers shall share the same complete vector. A failed
initialization can be retried, returns `-1` and sets `errno`.

The initial vector is retained for the lifetime of the WCRT instance. Updating
the `_environ` pointer leaves the initial vector accessible. Direct Windows
environment changes after the snapshot remain visible to `_dupenv_s`, which
reads the live process environment. [Microsoft `_environ` reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/environ-wenviron)
