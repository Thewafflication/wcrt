# REQ-0128 Microsoft allocation failure handler

WCRT shall expose the Microsoft `_callnewh` and `_set_new_mode` imports
and the handler registration and query functions in `<new.h>`. A direct
`_callnewh` call shall pass the requested size to the installed handler
and return one for any nonzero handler result. The initial state has no
handler and mode zero.

Mode one shall let failed `malloc`, `calloc` and `realloc` requests call
the handler and retry when it accepts. An unsuccessful allocation shall
set `errno` to `ENOMEM`. Invalid modes shall leave the active mode intact
and return `-1` with `EINVAL`. A failed reallocation shall preserve the
existing allocation. Handler callbacks can register or query handlers.

[Microsoft callnewh reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/callnewh),
[handler registration reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/set-new-handler),
and [mode reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/set-new-mode).
