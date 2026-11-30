# REQ-0095: GCC C++ narrow C99 DLL consumer and header foundation

WCRT shall expose the existing C99 additions in `<ctype.h>`, `<limits.h>`,
`<stdarg.h>`, `<stdio.h>` and `<stdlib.h>` to C++11 and later unless `WCRT_C89`
is selected. This includes `isblank`, long-long limits, `va_copy`, bounded and
variadic formatted I/O, `lldiv_t`, `_Exit`, long-long utilities, and floating/
integer conversions. C89/C99 selection and runtime implementations shall remain
unchanged. No new runtime exports or operating-system imports are required.

The C++ `<stdlib.h>` extension includes `strtold` and shall enforce the same
binary64 long-double contract as the wide surface through `<wcrt/cpp_abi.h>`.
GCC x64 consumers shall use `-mlong-double-64` and `-fno-builtin`. This now also
applies to the TC-0093 language consumer because it includes `<stdlib.h>`.
Incompatible extended-precision modes shall fail with an actionable diagnostic;
explicit C89 selection shall not activate the modern ABI check.

For C++11 and later without `WCRT_C89`, `<stddef.h>` shall provide a trivial,
standard-layout `max_align_t` suitable for the consumer compiler's scalar types.
It shall cover `long long`, `long double`, and GNU `__int128`/`__float128` where provided,
even when binary64 long double reduces the latter field's alignment. This is a
C++ header contract and does not imply a new C11 conformance claim. The native
x64 DLL consumer shall check that WCRT allocation meets this alignment.

TC-0095 shall compile independent/repeated C++11/20 headers, verify C89 absence,
and reject an incompatible long-double mode in both editions. Its C++20 DLL
consumer shall verify long-long conversions and signed division, float and
binary64 long-double conversions, errno on overflow, `isblank`, bounded output
including truncation, independently copied variadic argument traversal,
variadic string/stream scanning, and aligned allocation. The existing import
gate shall require the selected WCRT symbols and exclude host runtimes.
Both x64 Debug and Release shall retain tool/input/header hashes, exact commands,
expected negative diagnostics, imports and runtime results. Existing C89 and
affected C99 tests shall continue passing.

A separate compile-only standard-library assessment shall compile a C++20
`std::string`/`std::vector`/exception source using libstdc++ wrappers, WCRT C
headers and compiler built-ins with all default header search disabled. Wrapper
directories shall precede WCRT so `include_next` cannot skip it. The assessment
shall inspect included-header paths and reject dependencies outside those roots,
retain source/header/tool hashes and record the object's unresolved symbols.
Its result is `HeaderCompilePass`, not runtime compatibility: GNU startup,
allocation operators, exception handling, RTTI, libstdc++ linking/execution and
full WFC compatibility require further work.
