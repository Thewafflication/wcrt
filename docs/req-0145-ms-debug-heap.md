# REQ-0145 Microsoft debug heap allocation

WCRT shall provide `_malloc_dbg`, `_calloc_dbg`, and `_free_dbg` for WFC
debug libraries. Allocation shall preserve Windows heap alignment and
use the same new-handler policy as ordinary WCRT allocation. A debug
`malloc` block shall initially contain `0xCD`, a debug `calloc` block
shall contain zeros, and size overflow shall return null with `ENOMEM`.

`_msize`, `realloc`, and `free` shall accept WCRT debug allocations. The
heap shall retain the requested size, source file, line and block type
until release. Release shall report a damaged leading or trailing guard
and a mismatched explicit block type. `_free_dbg` shall accept `NULL`
and ordinary allocations from the shared WCRT heap.
