# REQ-0109 — Windows UTF-16 stream and directory paths

WCRT shall open native UTF-16 paths with `_wfopen` and expose `_wmkdir`,
`_wchdir` and `_wgetcwd`. The directory APIs use `<direct.h>` and
`_wfopen` uses `<stdio.h>`. The path goes to the Windows wide API so names
outside the active code page are preserved.

`_wfopen` accepts the existing WCRT stream modes expressed with UTF-16
characters. Read, write, append, update and text/binary translation use the
same parser and stream state as narrow `fopen`. An invalid argument or mode
sets `EINVAL`. The returned `FILE *` uses WCRT's stream ABI.

`_wmkdir` and `_wchdir` use the corresponding native Windows directory
operations and the existing narrow wrappers' error mapping. `_wgetcwd`
takes a capacity in wide code units. A null buffer requests WCRT allocation.
A nonpositive capacity with a null buffer queries the required size. The
caller frees any allocated result. A short supplied buffer fails with `ERANGE`.

TC-0109 exercises a non-ASCII directory and supplementary Unicode filename,
with creation, lookup, binary output, append, input, invalid modes and
ownership cleanup. The x86 import gate covers the wide Windows 2000 APIs.
