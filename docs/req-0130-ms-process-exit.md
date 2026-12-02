# REQ-0130 Microsoft process exit callbacks

WCRT shall expose the WFC startup imports _cexit, _c_exit, _crt_atexit
and _crt_at_quick_exit through process.h. The process table used by
_crt_atexit is shared with atexit. The quick table used by _crt_at_quick_exit
is shared with the C11 at_quick_exit declaration in stdlib.h.

Normal and quick cleanup shall drain their respective tables in reverse
registration order. Callbacks may register additional callbacks for the
same cleanup. A null Microsoft registration shall succeed without
scheduling a call, and the tables shall grow as memory permits.

_cexit shall run normal cleanup and return control to its caller.
_c_exit shall return after minimal cleanup and preserve the callbacks.
exit and quick_exit shall drain their respective tables and pass the
supplied status to Windows. WCRT streams write directly to Windows and
have no queued stream data in either returning cleanup path.

[Microsoft termination reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/exit-exit-exit),
[Microsoft callback registration reference](https://learn.microsoft.com/en-us/windows/win32/memory/crtatexit),
and [Microsoft quick-exit reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/quick-exit1).
