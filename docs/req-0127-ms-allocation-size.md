# REQ-0127 Microsoft allocation size query

WCRT shall export `_msize` for WFC's Debug C runtime imports. The
declaration is available from WCRT's `<stdlib.h>`. A live WCRT heap
allocation made with `malloc`, `calloc`, or `realloc` shall report its
byte size and preserve `errno`. A null pointer shall return `(size_t)-1`
and set `errno` to `EINVAL`.

The implementation queries the Windows process heap without adding an
entry to the legacy PE import set. The pointer must refer to a live
allocation on WCRT's process heap.
[Microsoft allocation-size reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/msize)
and [Windows heap query reference](https://learn.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heapsize).
