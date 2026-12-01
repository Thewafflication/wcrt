# REQ-0108 — Bounded GNU C++ threads on x64

The x64 GNU runtime probe shall support building Winpthreads 14.0.0 with
WCRT's `<setjmp.h>`. Every Winpthreads translation unit shall see the same
jump-buffer layout. GCC shall treat WCRT's context-saving function as
returning twice. The executable shall bind the save and restore symbols to
WCRT and bind pthread calls to the source-built archive.

The C++ probe shall compile with only the GNU C++ wrappers, selected upstream
Winpthreads headers, WCRT C headers and compiler built-ins. The Winpthreads
build itself uses the MinGW Windows SDK headers and overrides its jump header
with WCRT's. The runner shall record the selected source files and support
archive hashes. It shall verify the native PE TLS directory and
require WCRT and kernel32 as the sole executable import modules.

The test shall exercise `std::thread` creation and join, mutex and condition
variable synchronization, worker TLS isolation, and a C callback calling
`pthread_exit` to verify a real nonlocal return. It also runs the established
single-threaded parts of the GNU runtime probe. Debug and Release refer to the
WCRT DLL being tested.

The source-built archive uses WCRT's C nonlocal transfer semantics. Cancellation
across C++ frames with live destructors, concurrent CRT error state, and the
full WFC build still require qualification. The source version is
[MinGW-w64 14.0.0](https://github.com/mingw-w64/mingw-w64/tree/v14.0.0/mingw-w64-libraries/winpthreads).
