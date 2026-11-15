# REQ-0094: GCC C++ wide-character DLL consumer

WCRT shall expose its existing `<wchar.h>` and `<wctype.h>` interfaces in C++11
and later unless `WCRT_C89` is explicitly selected. The C99 visibility rules,
C89 isolation, runtime implementations and exported C ABI shall remain unchanged.
The C++ declarations shall use C linkage and WCRT's existing UTF-16 `wchar_t`,
32-bit `wint_t`, eight-byte `mbstate_t`, and 16-bit classification/mapping
descriptors. `WEOF` shall remain distinct from every valid wide character.

Because `<wchar.h>` includes `wcstold`, C++ consumers of this extended surface
shall use WCRT's eight-byte binary64 long-double ABI and 16-bit `wchar_t`.
The shared `<wcrt/cpp_abi.h>` checks these prerequisites at compile time. GCC's
extended-precision default shall produce an actionable diagnostic; the supported
GCC x64 configuration uses `-mlong-double-64`. GCC MinGW built-in assumptions
about its host runtime shall be disabled with `-fno-builtin`, preserving WCRT's
32-bit `wint_t` rather than changing it to match MinGW's 16-bit type.

TC-0094 shall compile repeated C++11/20 header inclusion, verify C89 absence,
and require rejection of an explicitly selected incompatible 80-bit long-double
configuration. A native C++20 consumer shall exercise wide string/memory
operations, classification/mapping and WEOF, restartable C-locale conversion,
64-bit integer and binary64 long-double parsing, variadic formatting/scanning,
and a temporary wide stream round-trip. It shall link against a GNU import
library generated from the matching WCRT DLL definition without default
libraries or host C headers. Import inspection shall require the tested WCRT
interfaces and reject host CRT/C++ runtime dependencies in both images.

The test shall retain the same identities, hashes, commands, import tables,
diagnostics and runtime output as TC-0093. Negative ABI checks are expected
compile failures, recorded explicitly. Both x64 Debug and Release runtime
configurations require evidence. Existing C wide-character suites shall remain
passing, including C89 isolation.

This requirement does not qualify prebuilt MinGW/libstdc++ binaries, GNU C++
startup, exceptions, RTTI, TLS, standard-library wrappers, other architectures,
or full WFC compatibility. A source-built C++ runtime must separately satisfy
WCRT's scalar and wide-type contracts before adoption.
