# REQ-0106 — Microsoft thread startup and exit

WCRT shall expose `_beginthreadex` and `_endthreadex` through `<process.h>`
and its DLL. The entry callback uses the Windows thread calling convention.
`_beginthreadex` accepts Windows security attributes, an optional stack size,
an argument, supported creation flags and an optional thread ID pointer.
It returns a pointer-sized native handle owned by the caller.

The adapter supports immediate start, suspended start and stack reservation.
A callback return becomes the Windows exit status. An explicit
`_endthreadex` exits the current thread with the supplied status. WCRT frees
its startup buffer before calling the entry function and releases it if thread
creation fails.

A null callback or unsupported flag returns zero with `EINVAL`. A startup
allocation failure sets `ENOMEM`. Native invalid parameters map to `EINVAL`,
thread or quota limits map to `EAGAIN`, and other creation failures map to
`EACCES`. Failed calls leave the caller's thread ID untouched.

TC-0106 shall check regular and suspended startup, caller-owned handles,
thread IDs, exit status, explicit exit, and invalid arguments. The adapter
uses the native Windows thread lifecycle. Broader Microsoft thread bookkeeping
and WCRT thread-local errno have separate requirements. See the [Microsoft thread creation contract](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/beginthread-beginthreadex).
