# REQ-0129 Microsoft stream locks

WCRT shall declare and export `_lock_file` and `_unlock_file` through
`<stdio.h>` for consumers such as the ARM64 GCC formatting library.
Each lock applies to one WCRT stream, including the three standard
streams. The owning thread can acquire it recursively and shall release
it once per acquisition.

Byte and wide stream I/O, including formatted operations, shall use the
same lock as explicit callers. A thread using a separate stream can
make progress while the first stream is locked. The lock belongs to the
stream object, and the lifetime of a stream remains the caller's
responsibility.

[Microsoft stream locking reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/lock-file).
