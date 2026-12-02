# REQ-0132 WFC compiler with ARM64 Windows GCC

WCRT shall build the pinned WFC compiler path with aarch64-w64-mingw32 GCC.
The probe shall compile the real lexer, parser, lowering pass and ARM64
emitter, with the interpreter's built-in function registry and WFC control
metadata. The executable shall link GNU C++ startup and libraries
statically and import only WCRT and kernel32.

On Windows ARM64 the probe shall parse a BASIC module, lower it, and
produce an ARM64 machine-code image. It shall also lex a date literal
whose conversion uses WCRT's calendar and formatting functions.

The test shall record compiler identity, WFC and dependency revisions,
input hashes and direct PE imports. A cross-link result records the
link and import checks. Native execution requires a Windows ARM64 host.
