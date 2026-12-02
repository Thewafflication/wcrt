# REQ-0114 Microsoft wide-string comparison and bounded copy

WCRT shall expose `_wcsicmp`, `_wcsnicmp`, `wcsnlen` and `wcsncpy_s` through
`<string.h>` and the modern `<wchar.h>` surface. The C++ array overload shall
derive the capacity from the array and call the same C entry point.

Comparison uses C-locale lowercase mapping and UTF-16 code unit order.
The bounded forms stop at the supplied limit or a terminator. A zero bound
does not read input. Invalid comparison pointers with nonzero bounds return
`_NLSCMPERROR` and set `EINVAL`.

`wcsncpy_s` treats capacity and count as UTF-16 code units. It appends a
terminator, leaves unused destination elements unchanged, and returns
`STRUNCATE` if `_TRUNCATE` was requested and the input exceeds capacity.
A regular count that would leave no room for the terminator returns `ERANGE`.
Invalid pointers or capacity return `EINVAL`. Errors set `errno` and clear
the first element when a writable destination is available. Success and
intentional truncation preserve `errno`. A zero count permits a null source.
[Microsoft wide comparison](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/stricmp-wcsicmp-mbsicmp-stricmp-l-wcsicmp-l-mbsicmp-l)
[Microsoft secure wide copy](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strncpy-s-strncpy-s-l-wcsncpy-s-wcsncpy-s-l-mbsncpy-s-mbsncpy-s-l)
