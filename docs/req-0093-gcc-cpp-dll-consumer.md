# REQ-0093: Bounded GCC C++ DLL consumer foundation

WCRT shall support a bounded x64 GCC C++20 language consumer through its C DLL
ABI, with no host C or C++ runtime dependency in either the consumer or WCRT.
This foundation does not establish WFC's complete C++ compatibility profile.

`<stddef.h>` shall preserve the compiler's built-in C++ `wchar_t` without a
typedef redeclaration. Its C type declarations and the VC6 x86 C branch shall
remain unchanged. In C++11 and later, `<stdint.h>` shall expose the existing
fixed-, least-, fast-, pointer-, and greatest-width integer types, limits, and
constant macros unless `WCRT_C89` is explicitly selected. The existing C89/C99
selection behavior shall remain unchanged. Independent header checks cover
C++11 and C++20, repeated inclusion, constant expressions, widths and signedness.

The DLL consumer shall compile using only packaged WCRT headers, generate a
GNU x64 import library from the matching WCRT definition, and link with
`-nostdlib` and an explicit entry point. It shall verify C++20 language features,
automatic-object destruction, WCRT allocation/free, temporary stream round-trip,
shared errno storage, and execution of a WCRT `atexit` callback on normal exit.
With the REQ-0095 C++ `<stdlib.h>` extension, this consumer uses
`-mlong-double-64` to satisfy WCRT's explicit binary64 scalar ABI contract.
The consumer shall import its tested runtime interfaces from `wcrt.dll` and
Windows process termination from `kernel32.dll`. Both images' import tables
shall be inspected before execution; any host CRT or C++ runtime dependency
shall fail the test.

TC-0093 shall retain compiler/target identity, tool/input/header hashes, exact
commands and diagnostics, import tables, executable hash, output and status.
An absent compiler or runtime is unavailable evidence, not a passing cell.

The test entry point deliberately bypasses GNU startup and uses no dynamic
static initialization, C++ allocation operators, exceptions, RTTI, TLS or
libstdc++. It compiles with exceptions and RTTI disabled. None of those features,
the existing TinyCC static archive, other architectures, or a Windows 2000
execution claim is included in this requirement. Each needs separate retained
qualification before WFC adoption. The public library, startup and compiler
runtime packaging remain unchanged by this foundation.
