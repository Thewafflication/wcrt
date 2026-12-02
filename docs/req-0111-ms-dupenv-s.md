# REQ-0111 Microsoft environment value duplication

`<stdlib.h>` shall declare `_dupenv_s` using the default C calling convention.
The function obtains the current process value using Windows' case-insensitive
environment lookup. It returns an independent WCRT-allocated buffer and, if
requested, its size including the terminator. The caller releases it with
`free`. A missing variable returns success, a null pointer and a zero count.
A present empty variable returns a one-byte buffer containing the terminator.

A null destination or name returns `EINVAL`. Allocation failure returns
`ENOMEM` and other operating system errors return `EIO`. Errors set `errno`
and clear any supplied outputs. Success preserves `errno`. The function uses
the live process environment and handles a size change between query and
copy. The WFC CLI uses this entry point. [Microsoft `_dupenv_s` reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/dupenv-s-wdupenv-s)
