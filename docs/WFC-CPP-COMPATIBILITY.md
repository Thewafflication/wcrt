# WFC C++ compatibility work plan

The x86 and x64 GCC WFC command-line targets, dynamic packages, and shared
components run against the WCRT DLL. The GCC compiler probe also passes on
native Windows ARM64. Full WFC distribution compatibility remains in progress.
Work branch: `codex/wfc-cpp-library-compatibility`.

## Objective

Make every import required by WFC and its distributed C++ dependencies resolve
with verified ABI and behavior, while preserving WCRT's existing C consumers
and applicable Windows 2000 gates. Prefer GCC/G++ when TinyCC is insufficient.

## Initial evidence

The retained [matrix](evidence/wfc-imports/matrix.csv) identifies 1,148 distinct
architecture/module/symbol/import-kind rows from eight existing local binaries,
with 2,665 total import entries. The [summary](evidence/wfc-imports/summary.json)
retains binary hashes, paths relative to WFC's build directory, counts, and
source checkout context. All ABI and compatibility cells remain `unassessed`.
Provider labels identify work queues; they do not establish compatibility.

The inspected WFC checkout was clean at
`9bb45ac5bdad0753ef9dfbe298c9363768f76276`. These outputs were not rebuilt for
this inventory, so that revision is not proof of their source provenance.

| Inputs | Coverage | Validation |
| --- | --- | --- |
| x64 Debug and Release | `wfc.exe`, `wfcrt.dll`, `wfcvbrun.dll` in each configuration | Every module/symbol pair independently agrees with MSVC 14.44.35207 `dumpbin /imports` |
| x86 and ARM64 Debug | Existing `wfc.exe` only | Parsed, not executed; remaining DLL/configuration coverage pending |

The unique matrix contains 358 compiler-runtime rows, 320 C-runtime rows,
463 Windows API rows, and seven unclassified rows. It includes ordinals as
`#number`, which must remain associated with their original provider DLL.
An ordinal cannot be substituted by matching a function name alone.

This is an initial inventory, not every required import: shared control DLLs,
recursive runtime dependencies and forwarded exports, remaining target/configuration
cells, and statically linked runtime requirements still need coverage. Existing
old build directories cannot establish the current release's dependency closure.

## Controlled MSVC distribution inventory

The controlled rebuild used WFC revision `b413c96358c1f61347eb39a7a27f7f1c9002c5b0`
and its pinned submodules. It produced Debug and Release variants for x86,
x64, and ARM64 with shared controls. The [controlled matrix](evidence/wfc-imports/controlled-matrix.csv)
records exact direct and delayed imports for all ten distribution binaries in
each variant, including the separately x86 Windows 2000 executable. Every
binary agrees with Visual Studio `dumpbin /imports`.

The [controlled summary](evidence/wfc-imports/controlled-summary.json) records
binary and provider hashes, tool versions, API-set bindings, and resolution
counts. The x86 and x64 graphs resolve every recorded dependency through
the supplied Visual Studio, Windows and WFC modules. The ARM64 graphs
resolve the supplied C and C++ runtimes, with ARM64 Windows system images
still needed to resolve the remaining operating-system symbols. The native
x86 and x64 WFC Debug and Release executables report `wfc 0.8.32`.

## Compiler findings and decision

WFC's `architecture/adr-0003-cmake-toolchain.md` selects C++20 and MSVC and
explicitly identifies TinyCC as a C compiler unsuitable for its C++ front end.
`architecture/adr-0002-wcrt-integration.md` historically leaves the C++ ABI and
standard library compiler-owned. The new WCRT roadmap priority expands that
boundary for WFC-required support; WFC's integration contract will need a
corresponding reviewed update before adopting it.

The local binaries require `msvcp140[d].dll`, `vcruntime140[d].dll`,
`vcruntime140_1[d].dll`, and UCRT modules. Examples include
`__CxxFrameHandler4`, `_CxxThrowException`, `__RTDynamicCast`, decorated
`std::` functions, and UCRT stream, startup, allocation, and locale interfaces.
Providing only C function exports cannot satisfy this dependency set.

GCC/G++ is the preferred candidate for a source rebuild of WFC and its C++
dependencies. Do not treat such a rebuild as resolving the current MSVC binary
ABI: preserve the current inventory and generate a separate GCC-built matrix.
No `gcc` or `g++` command was initially available on PATH. Qualification now
uses the portable x64 [w64devkit 2.11.0 release](https://github.com/skeeto/w64devkit/releases/tag/v2.11.0),
which reports GCC 16.2.0 and target `x86_64-w64-mingw32`. Its archive was
downloaded into ignored `output/toolchains`, verified against the release
asset's SHA-256 digest, and extracted locally without changing system PATH.
The digest and compiler identity are retained with the qualification evidence.
TinyCC remains the WCRT C build baseline.

## Verified GCC DLL foundation

[REQ-0133](req-0133-gcc-cpp-dll-consumer.md) defines the first bounded consumer
contract. `<stddef.h>` now preserves C++'s built-in `wchar_t`, and `<stdint.h>`
exposes its existing integer surface to C++11 and later while preserving explicit
`WCRT_C89` isolation. No runtime functions or Windows imports were added.

The consumer compiles C++20 concepts/templates and automatic destruction,
calls WCRT allocation, strings and temporary-stream I/O, shares WCRT errno and
standard-output data, and exits through a WCRT callback. Compilation excludes
host header search. Linking uses a GNU import library generated from WCRT's
definition, `-nostdlib`, and an explicit entry point. Import inspection verifies
that the executable depends only on WCRT/kernel32 and WCRT only on kernel32.

| Gate | Result |
| --- | --- |
| GCC consumer against fresh x64 Release WCRT | [Pass](evidence/wfc-cpp/gcc-x64-release.json) |
| GCC consumer against fresh x64 Debug WCRT | [Pass](evidence/wfc-cpp/gcc-x64-debug.json) |
| C++11/20 integer headers, repeated includes and C89 isolation | Pass in both consumer records |
| Existing TinyCC x64 C89 suite | All 15 cases pass |
| Existing TC-0022 integer presence/behavior and C89 regression | Pass |
| Existing TinyCC x64 Release static/DLL, POSIX and complex consumers | Pass |
| Import-inventory and consumer import-gate Python tests | 10 tests pass |

Run the bounded qualification after building WCRT, for example:

```powershell
./tools/build-wcrt.ps1 -Architecture x64 -Configuration Release `
  -TinyCc ../tcc_package/out/build/x64-debug/package/tcc.exe `
  -OutputRoot output/gcc-cpp-probe/wcrt
python tools/test-gcc-cpp-consumer.py `
  --gxx output/toolchains/w64devkit-2.11.0/w64devkit/bin/g++.exe `
  --wcrt-build output/gcc-cpp-probe/wcrt/x64/Release `
  --output output/gcc-cpp-probe/qualified
```

The runner records its own/source/header/tool/input hashes, compiler identity,
commands, diagnostics, import tables and execution output. Retained evidence
uses `{repository}` and `{tcc_package}` in place of machine-specific paths.
It records uncommitted source context and does not claim release qualification.

## Verified GCC wide-character foundation

[REQ-0134](req-0134-gcc-cpp-wide-consumer.md) extends the existing C DLL ABI to
C++11/20 `<wchar.h>` and `<wctype.h>` consumers. The new `<wcrt/cpp_abi.h>`
checks 16-bit `wchar_t` and WCRT's binary64 long-double contract. Incompatible
GCC extended-precision modes now fail with an explicit `-mlong-double-64`
diagnostic when the wide surface is selected. C89 selection remains isolated
and does not activate those checks.

The consumer verifies wide strings/memory, classification/mapping, the full
32-bit WEOF sentinel, restartable C-locale conversion, 64-bit integer and
binary64 long-double parsing, wide variadic formatting/scanning and a temporary
wide stream round-trip. It uses `-mlong-double-64` and `-fno-builtin`: GCC's
MinGW built-ins assume a 16-bit `wint_t`, while WCRT's stable ABI uses 32 bits.
The same host-header exclusion, no-default-library link and import gate apply.

| Gate | Result |
| --- | --- |
| Wide consumer against fresh x64 Release WCRT | [Pass](evidence/wfc-cpp/gcc-wide-x64-release.json) |
| Wide consumer against fresh x64 Debug WCRT | [Pass](evidence/wfc-cpp/gcc-wide-x64-debug.json) |
| Independent/repeated C++11/20 wide headers and C89 isolation | Pass in both records |
| Explicit incompatible 80-bit long-double modes | Rejected as expected in both C++ editions |
| Existing TinyCC TC-0031, TC-0032 and TC-0033 wide suites | Presence, C89 isolation and behavior pass |
| Previous TC-0133 Release language consumer | Pass after the runner extension |
| Consumer import-gate Python tests | Four cases pass, including profile-specific required imports |

Use the existing qualification command with `--profile wide` and a distinct
output directory. Historical REQ-0133 evidence remains retained unchanged;
the wide records identify this later work set's exact source/header/tool hashes.

## Verified GCC narrow C99 and standard-library header foundation

[REQ-0135](req-0135-gcc-cpp-narrow-consumer.md) exposes the existing C99
interfaces in `<ctype.h>`, `<limits.h>`, `<stdarg.h>`, `<stdio.h>` and `<stdlib.h>`
to C++11 and later while preserving explicit C89 isolation and C behavior.
The C++ `<stdlib.h>` extension enforces the binary64 ABI because it now declares
`strtold`; all three consumer profiles use `-mlong-double-64 -fno-builtin`.
This flag requirement also applies to earlier language consumers that include
modern `<stdlib.h>`; their earlier evidence remains a historical baseline.

C++ `<stddef.h>` now supplies `max_align_t`, including available GNU extended
scalar types even with binary64 long double. The narrow consumer verifies type
alignment and WCRT allocation, signed/unsigned 64-bit conversions, signed division,
float/long-double parsing, overflow errno, blank classification, bounded output
and truncation, independent `va_copy` traversal, and variadic string/stream input.
No runtime implementations, exports or OS imports were added.

| Gate | Result |
| --- | --- |
| Narrow consumer against fresh x64 Release WCRT | [Pass](evidence/wfc-cpp/gcc-narrow-x64-release.json) |
| Narrow consumer against fresh x64 Debug WCRT | [Pass](evidence/wfc-cpp/gcc-narrow-x64-debug.json) |
| Independent/repeated C++11/20 narrow headers and C89 isolation | Pass in both records |
| Explicit incompatible 80-bit long-double modes | Rejected as expected in both C++ editions |
| Previous language and wide Release consumer profiles | Pass with the updated scalar contract |
| Existing TinyCC x64 C89 suite | All 15 cases pass |
| Existing TC-0023, TC-0025, TC-0028, TC-0029 and TC-0030 | Pass, including their C89 and exit/varargs/I/O checks |
| Import inventory and consumer import-gate Python tests | 12 cases pass |
| Isolated C++20 string/vector/exception source | [HeaderCompilePass](evidence/wfc-cpp/standard-library-header-pass.json) |

Run the existing DLL qualification with `--profile narrow` and a distinct
output directory. The separate header gate is:

```powershell
python tools/test-gcc-stdlib-headers.py `
  --gxx output/toolchains/w64devkit-2.11.0/w64devkit/bin/g++.exe `
  --wcrt-include output/gcc-cpp-probe/wcrt/x64/Release/include `
  --output output/gcc-cpp-probe/stdlib-narrow
```

That gate disables default C/C++ header search, orders libstdc++ wrappers before
WCRT and compiler headers, audits every included-header path, and retains hashes
for 106 included headers in this run. It records unresolved object symbols rather
than claiming executable compatibility. The remaining references include GNU
startup, allocation/deallocation operators, exception handling, unwind and RTTI
machinery. The compile result does not qualify prebuilt support-library ABIs.

## Verified bounded GNU runtime

The x64 probe under [REQ-0105](req-0105-gcc-cpp-runtime-probe.md) links the
selected w64devkit support archives to WCRT and exercises a single-threaded
explicit-entry executable. It verifies native TLS access, static construction and
destruction, vector and string operations, exception unwinding and RTTI. It
exercises WCRT allocation, the `_errno` accessor, the system RNG, and
`<cmath>` classification and fused multiply-add. The
executable imports only WCRT and kernel32. WCRT imports only kernel32.

MinGW's startup archive supplies `_tls_index`. Winpthreads supplies the mutexes
used by the prebuilt exception allocator. Its pointer-sized mutex layout differs
from WCRT's struct, so the runner checks the linker trace and rejects pthread
imports from WCRT. `_errno` returns WCRT's process-wide `wcrt_errno` so both
calling conventions see errors written by WCRT. Thread-local CRT errno remains
an ABI migration.

The [Debug evidence](evidence/wfc-cpp/gnu-runtime-x64-debug.json) and
[Release evidence](evidence/wfc-cpp/gnu-runtime-x64-release.json) record the
build, import audit and execution. Reproduce with the existing
`tools/test-gcc-stdlib-headers.py` runner by passing `--wcrt-build` with the
directory containing the matching DLL, definition and packaged headers.

C++11 and later expose WCRT's C99 math declarations and evaluation types with
the binary64 scalar ABI enforced. The Release and Debug probes check `fma` and
`fmal` through the DLL. TC-0035 checks the C99 math surface and C89 isolation.

C++11 and later also receive the wide `timespec` layout. The opt-in
`WCRT_GNU_CPP` profile adds the error constants required by the selected GNU
library. The runtime probe checks calendar time, `from_chars` overflow, and
the Windows-to-`std::errc` access-denied mapping. The normal and C89 header
modes keep the GNU constants hidden.

## Verified source-built GNU threading

[REQ-0108](req-0108-gcc-cpp-thread-probe.md) rebuilds all Winpthreads 14.0.0
units with WCRT's jump-buffer header. The compiler sees the
`returns_twice` declaration, and the linker binds both context operations
to WCRT. This avoids mixing the Microsoft jump-buffer layout in the prebuilt
archive with WCRT's different layout.

The GNU thread consumer uses a C++ worker, mutex and condition variable,
checks per-thread TLS, and joins a pthread that exits through WCRT's
nonlocal transfer. Its header search includes the upstream thread declarations
before the WCRT C headers and excludes MinGW's host CRT headers. Individual
compile assessments also passed for `<filesystem>`, `<fstream>`, `<iostream>`,
`<regex>` and `<random>` in this configuration.

Obtain the MinGW-w64 14.0.0 [source archive](https://codeload.github.com/mingw-w64/mingw-w64/tar.gz/refs/tags/v14.0.0).
The assessed archive SHA-256 is
`d71cc644cd5a37c337f2719f3e0c79d89e8d8d5fb9e2952a62d3fa23623dc137`.
Pass the extracted `mingw-w64-libraries/winpthreads` directory as
`--winpthreads-source` alongside `--wcrt-build` and `--gxx`.
See the [Debug evidence](evidence/wfc-cpp/gnu-thread-x64-debug.json) and
[Release evidence](evidence/wfc-cpp/gnu-thread-x64-release.json).

## Verified GNU file streams and Unicode paths

[REQ-0110](req-0110-gcc-cpp-file-streams.md) runs regex matching, string and console
output, and a binary file round trip through a UTF-8 path containing a
supplementary character. It runs alongside the existing threading and C++
runtime checks. The PE audit confirms wide file open, 64-bit stream positioning
and bounded string lengths come from WCRT. Only WCRT and kernel32 are imported.

The packaged GNU archive uses a different `mbstate_t` layout. The assessment
builds the matching GCC source for the affected file-stream and conversion
facet types with WCRT headers. The rebuilt units and their consumer use distinct
names for those types to avoid linking to the prebuilt layout. The probe
installs the matching narrow and wide locale facets. GNU `tellg`, `tellp` and
`std::fpos` seek instantiations also use WCRT's conversion state. WFC's package
reader uses the `seekg` position overload. The probe links the selected MinGW
extension archive for GNU numeric and formatting helpers.

Pass `--libstdcxx-source` with the `libstdc++-v3` directory of the matching
[GCC 16.2.0 source](https://github.com/gcc-mirror/gcc/tree/releases/gcc-16.2.0/libstdc%2B%2B-v3)
in addition to the existing threaded-probe arguments. The runner records the
four GCC source inputs, the local position instantiations and their hashes. See the
[Debug evidence](evidence/wfc-cpp/gnu-streams-x64-debug.json) and
[Release evidence](evidence/wfc-cpp/gnu-streams-x64-release.json).

## Verified WFC lexer and parser

[REQ-0113](req-0113-gcc-wfc-frontend.md) links the actual WFC lexer and parser
against WCRT using the GNU runtime probe. The initial native run exposed an
error in WCRT decimal formatting: `%.17g` converted the exact OLE Automation
date serial `45365` to `45364.999999999993`. The formatter now expands binary64
values exactly before rounding. TC-0029 covers that case, notation changes
after rounding, ties, the largest finite value and the smallest subnormal.

The probe checks the exact date token, parses a procedure with a yearless date
and audits WCRT's `snprintf` and `_localtime64_s` imports. Pass `--wfc-source`
with the WFC repository root and the existing threaded-probe arguments.
The [Debug evidence](evidence/wfc-cpp/wfc-frontend-x64-debug.json) and
[Release evidence](evidence/wfc-cpp/wfc-frontend-x64-release.json) include the
GNU file-stream checks and identify the WFC source inputs and revision.

## Verified x86 and x64 GCC WFC command-line executables

[REQ-0116](req-0116-gcc-wfc-cli.md) builds the actual `wfc.exe`, its static
control libraries, and SQLite from the WFC checkout. The runner derives
the required sources from the CMake/Ninja target graph. It links with WCRT
console startup, the GNU constructor bridge, and the previously qualified
threading and stream units. The matching Windows SDK headers are available
after WCRT headers. The runner rejects an SDK C header that supplants a
packaged WCRT header. It retains warnings and applies `-fpermissive` to the
COM automation translation unit for the selected MinGW SDK's DECIMAL
declaration.

The [Debug evidence](evidence/wfc-cpp/wfc-cli-x64-debug.json) and
[Release evidence](evidence/wfc-cpp/wfc-cli-x64-release.json) record 515 imports
each on x64. The [x86 Debug evidence](evidence/wfc-cpp/wfc-cli-x86-debug.json)
and [x86 Release evidence](evidence/wfc-cpp/wfc-cli-x86-release.json) record
508 each. The executable imports WCRT and Windows DLLs. WCRT supplies `snprintf`,
`_localtime64_s`, `__p__environ`, `_dupenv_s`, and `_wfopen`, and imports only
kernel32. The executable reports its version, evaluates BASIC expressions,
formats a date, reads the environment, and runs an on-disk program through
the interpreter and native compiler. The 149 WFC CTest cases selected by
`^TC-MP000[12]-.*cli$` also pass for each architecture and WCRT configuration.

Reproduce the executable and import audit with the matching source roots:

```powershell
python tools/test-gcc-wfc-cli.py `
  --gxx output/toolchains/w64devkit-2.11.0/w64devkit/bin/g++.exe `
  --wfc-source ../wfc `
  --wcrt-build output/build/x64/Release `
  --winpthreads-source <mingw-w64-source>/mingw-w64-libraries/winpthreads `
  --libstdcxx-source <gcc-source>/libstdc++-v3
```

For x86, pass the kit's `i686-w64-mingw32-g++.exe` and a matching x86 WCRT
package. The runner supplies a Windows 10 SDK target for WFC's DPI APIs. The
standalone Windows 2000 C import gate still applies to the WCRT DLL.
The `--wfc-source` runtime probe also passes with x86 [Debug](evidence/wfc-cpp/wfc-frontend-x86-debug.json)
and [Release](evidence/wfc-cpp/wfc-frontend-x86-release.json) WCRT. It exercises
the source-built Winpthreads archive, Unicode streams, and the WFC parser.

## Verified GNU WFC runtime DLL

[REQ-0117](req-0117-gcc-wfc-runtime-dll.md) builds and loads the actual
`wfcrt.dll` with x86 and x64 Debug and Release WCRT. The DLL exposes
`wfc_entry` at ordinal 1 and `wfc_runtime_version` at ordinal 2. The loader
executes the version and BASIC workloads through these exports. A separate
DLL proves constructor and exception behavior and runs its exit callback and
destructor in the expected order on two explicit unloads. The test loader
and lifecycle fixture import only WCRT and kernel32.

Pass `--runtime-dll` to the WFC CLI runner to reproduce the tests. The DLL
startup keeps GNU exit callbacks with their module. The WFC bridge installs
the file-stream locale facets on first entry, after the DLL has loaded.
Evidence is available for x86 [Debug](evidence/wfc-cpp/wfc-runtime-x86-debug.json)
and [Release](evidence/wfc-cpp/wfc-runtime-x86-release.json) and x64
[Debug](evidence/wfc-cpp/wfc-runtime-x64-debug.json) and
[Release](evidence/wfc-cpp/wfc-runtime-x64-release.json).

## GNU WFC launcher and native dynamic packaging

[REQ-0119](req-0119-gcc-wfc-dynamic-package.md) adds the actual `wfcl.exe`
launcher, which locates and loads the adjacent GNU `wfcrt.dll`. Add
`--package-with` and the path to a matching WCRT-backed GCC `wfc.exe` to
exercise the packager. The [x86](evidence/wfc-cpp/wfc-dynamic-x86-release.json)
and [x64](evidence/wfc-cpp/wfc-dynamic-x64-release.json) Release WCRT runs
check the launcher's version and BASIC execution, then build and run a native
dynamic package. The package retains the launcher imports and prints `42`.

## GNU WFC shared controls, ADODB and VB runtime

[REQ-0120](req-0120-gcc-wfc-components.md) exercises the WFC shared builds of
`mscomctl.ocx`, `mscomct2.ocx`, `comdlg32.ocx`, `mswinsck.ocx`,
`msado15.dll`, and `msvbvm60.dll`. The
[x86](evidence/wfc-cpp/wfc-components-x86-release.json) and
[x64](evidence/wfc-cpp/wfc-components-x64-release.json) runs use Release WCRT.
They verify native load and unload, class factory activation and release, the
ADODB embedded type library, and VB string reversal by name and by ordinal.
The components retain the reference COM entry point ordinals. The VB runtime
retains all 635 named exports and their ordinals. The source build uses GNU
C++ names for the controls' C++ interfaces. Its test runner builds ADODB's
type library from the WFC IDL using the Windows SDK's MIDL tool.

## GNU WFC shared-control distribution

[REQ-0122](req-0122-gcc-wfc-shared-distribution.md) qualifies the GCC
`wfc.exe` and `wfcrt.dll` with all four shared control providers.
The [x86](evidence/wfc-cpp/wfc-shared-x86-release.json) and
[x64](evidence/wfc-cpp/wfc-shared-x64-release.json) Release cases each
passed 149 selected WFC CLI tests. The WFC packager copied the runtime
and controls beside the packaged executable, which printed `42`.
The test supplies the adjacent WCRT DLL.

The [GNU release matrix](evidence/wfc-imports/gnu-shared-release-matrix.csv)
records each import from the nine GNU distribution binaries and WCRT.
All 2,352 x86 and 2,390 x64 entries resolved against the supplied WFC
and Windows providers. Direct and delayed imports agreed with `dumpbin`
for all 20 binaries. The graph follows exported Windows forwarders and
treats the Windows system modules as leaf providers.

The Windows resource step preserves the COFF symbols and the CodeView record
that points to the Debug PDB. Rebuilt x86, x64, and ARM64 WCRT Debug DLLs
passed `dumpbin` import parsing, CodeView identity, and PE checksum checks.
The x86 Debug DLL passed the Windows 2000 import gate.

The [x86 Debug](evidence/wfc-cpp/wfc-shared-x86-debug.json) and
[x64 Debug](evidence/wfc-cpp/wfc-shared-x64-debug.json) runs passed the same
CLI selection and native package checks with Debug WCRT. Every import and
resolved provider matched the Release matrix for its architecture.

Pass the TC-0120 output to `tools/test-gcc-wfc-cli.py --control-directory`
when building the CLI. Reuse the same directory with `--runtime-dll` and
pass the resulting CLI to `--package-with` to test bundling. To reproduce
the CLI test selection, configure the WFC test tree with
`-DWFC_OCX_SHARED=ON -DWFC_BUILD_TESTS=ON`, stage the qualified CLI,
WCRT and controls beside the configured CLI path, and run CTest with
`-R '^TC-MP000[12]-.*cli$'`.

## Numeric behavior and Windows 2000 relink

[REQ-0125](req-0125-gcc-wfc-math.md) qualifies the GNU math adapter.
The x86 CLI and x64 runtime DLL reported BASIC error 6 for exponential and
power overflow through both execution modes. Native x86 and x64 C89 and
C99 math tests passed. The binary64 square root matched the installed
UCRT in 50,006 comparisons. [Math evidence](evidence/wfc-cpp/wfc-math-overflow.json)

[REQ-0126](req-0126-wfc-win2000-repin.md) relinks the actual x86
`wfcw2k.exe` with the current WCRT archive. On the current Windows host,
34 supported legacy programs matched native WFC output, error output, and
exit status. WFC refused 21 unsupported programs and passed the default and
explicit target checks. The 56 imports all fit the union of the existing
Windows 2000 WFC and WCRT policies. WFC's own list needs the 25 additions
recorded in the evidence when it repins WCRT. [Legacy evidence](evidence/wfc-cpp/wfc-win2000-repin.json)

## Remaining compiler integration gaps

[Failed qualification records](evidence/wfc-cpp/qualification-gaps.json) retain
the actual static-link and standard-library compile commands and diagnostics.

The experimental GCC 17 snapshot for `aarch64-w64-mingw32` compiled and
linked the language, wide, and narrow C++20 consumers against ARM64 WCRT.
A static GNU throw/catch probe also linked using the compiler's SJLJ ABI.
The four executables import WCRT and kernel32. Native Windows ARM64
execution and the full WFC target graph still need coverage.
[ARM64 link evidence](evidence/wfc-cpp/gcc-arm64-link.json)
and [Arm GNU toolchain release](https://github.com/arm/gnu-toolchain-for-windows-on-arm64/releases/tag/v2026.11.28).

[REQ-0132](req-0132-gcc-wfc-arm64-compiler.md) links the real WFC lexer,
parser, lowering pass and ARM64 emitter, with the relevant interpreter
and control metadata units. The PE import audit counts 128 WCRT and 42
kernel32 entries. The runner isolates the MinGW SDK declarations for
Win32 gthreads and keeps WCRT's conversion types active. The pinned probe
also passed on native Windows ARM64. [ARM64 compiler link evidence](evidence/wfc-cpp/wfc-arm64-compiler-link.json)
[Native execution evidence](evidence/wfc-cpp/wfc-arm64-compiler-native.json)

The **Build and test WCRT** workflow accepts the `wfc_arm64_probe` dispatch
input. It links the pinned WFC compiler sources on Linux ARM64 using the
verified WCRT build from that workflow run. The Windows ARM64 job checks
both staged binary digests, runs the compiler probe, and records the result.

```sh
python3 tools/test-gcc-wfc-arm64-compiler.py \
  --gxx /path/to/aarch64-w64-mingw32-g++ \
  --dlltool /path/to/aarch64-w64-mingw32-dlltool \
  --sdk-include /path/to/aarch64-w64-mingw32/include \
  --wfc-source ../wfc --wcrt-build output/build/arm64/Release
```

An isolated x64 GCC source assessment also compiled WFC's x64 emitter,
project loader and CLI entry translation units. The entry unit uses
[`_dupenv_s`](req-0111-ms-dupenv-s.md), which now passes source, static and DLL
tests on x86 and x64. The lexer uses [`_localtime64_s`](req-0112-ms-localtime-s.md)
through the Windows form of `localtime_s`. That API passes the same native
gates, and its results matched the test host's UCRT for 17 seasonal and boundary
timestamps without a CRT `TZ` override. The MinGW Windows SDK headers declare a
different `wint_t`; WFC units that combine those headers with WCRT's wide
headers need a consistent type-selection rule before a full source build.
[REQ-0114](req-0114-ms-wide-string-compat.md) supplies wide comparison,
bounded length and secure copy. The copy includes the C++ array overload used
by the WFC Windows UI. Native x86 and x64 source, static and DLL tests pass.
[REQ-0115](req-0115-ms-narrow-environment.md) supplies the narrow process
environment vector used by `Environ(n)`. Native x86 and x64 tests cover the
vector's encoding, simultaneous first reads and separation from live lookups.
[REQ-0121](req-0121-ms-wide-path-components.md) supplies Microsoft's bounded
wide path construction and splitting imports from the WFC Debug inventory.
Native x86 and x64 tests cover source, static and DLL consumers. The x64
comparison with the installed UCRT matched the return codes and outputs of
4,500 construction calls and 3,600 splitting calls. WCRT honors a declared
zero capacity when rejecting an invalid split output.
[REQ-0123](req-0123-ms-module-startup.md) covers the five initializer and
module exit table imports. Native x86 and x64 tests exercise two independent
tables, calls that register another callback during execution, and 128
registrations from four threads. ARM64 passed the compile and link checks.
[REQ-0124](req-0124-ms-math-classification.md) covers five floating-point
classification and sign imports. The functions reproduce the installed
UCRT's class codes. Native x86 and x64 source, static and DLL tests pass,
including signaling NaNs and signed zero. ARM64 passed compile and link.
[REQ-0127](req-0127-ms-allocation-size.md) supplies `_msize` for the
WFC Debug import inventory. Source, static and DLL consumers passed on
x86 and x64. ARM64 linked and the x86 Windows 2000 import gate passed.
[REQ-0128](req-0128-ms-new-handler.md) supplies the allocation retry mode
and installed-handler calls used by the MSVC WFC distribution. Native
x86 and x64 source, static and DLL consumers passed with the C89 and
C99 utility regressions. ARM64 passed compile and link.
[REQ-0129](req-0129-ms-stream-locks.md) supplies `_lock_file` and
`_unlock_file`, which the ARM64 GCC formatting library uses. The locks
serialize WCRT stream I/O with explicit acquisitions. Native x86 and x64
source, static and DLL consumers passed the recursive locking test.
ARM64 compile and link checks and the Windows 2000 x86 import gate passed.
[REQ-0130](req-0130-ms-process-exit.md) supplies the normal and quick exit
callbacks required by MSVC WFC. Native x86 and x64 tests covered source,
static and DLL consumers, including 128 registrations from four threads.
The returning cleanup order and null Microsoft registrations matched the
installed UCRT on x64. ARM64 passed compile and link.
[REQ-0131](req-0131-ms-narrow-argv.md) supplies the WFC startup imports
for argument configuration and access. The WCRT console entry uses the
same vector it exposes to the application. Native x86 and x64 source,
static and DLL consumers passed. On x64, 924 command-line and mode
comparisons matched the installed UCRT. ARM64 compiled and linked.
[REQ-0136](req-0136-ms-runtime-failure.md) supplies the WFC DLL filter and
fatal invalid-argument imports. Native x86 and x64 source, static and DLL
tests passed. The filter dispositions and fast-failure status matched
the installed UCRT on x64. ARM64 compiled and linked.
[REQ-0137](req-0137-ms-thread-settings.md) supplies the WFC thread locale
selector and Microsoft invalid parameter dispatch. Native x86 and x64
source, static and DLL tests passed. An additional load and unload test
ran 1200 cycles on each architecture with both TLS slots allocated.
ARM64 compiled and linked.
[REQ-0138](req-0138-ms-stdio.md) supplies the four `__stdio_common_*`
formatting imports in the controlled WFC matrix. Native x86 and x64
source, static and DLL tests passed. On x64, 102 comparison results
matched the installed UCRT across buffer, validation and format options.
ARM64 compiled and linked.
[REQ-0139](req-0139-ms-termination.md) supplies the application type,
executable TLS callback and termination imports. Native x86 and x64
source, static, DLL and GUI startup tests passed. Returning cleanup order
and default fast-failure status matched the installed UCRT. ARM64 compiled
and linked.
[REQ-0140](req-0140-ms-seh-exe.md) supplies the executable exception filter.
Native x86 and x64 source, static and DLL tests passed. The x64 filter
results and handler arguments matched the installed UCRT, including all
nine floating-point subtypes. ARM64 compiled and linked.
[REQ-0141](req-0141-ms-matherr.md) supplies `__setusermatherr` for WFC
startup. Native x86 and x64 source, static and DLL consumers passed, and
ARM64 compiled and linked. The x64 UCRT comparison covered callback
records, suppression of `errno` updates and function-specific use of
the replacement result.
[REQ-0142](req-0142-ms-commode.md) supplies WFC's stream commit default.
Native x86 and x64 source, static and DLL tests passed, and ARM64 compiled
and linked. Explicit commit modes matched the installed UCRT on a regular
file and the Windows null device. WCRT's global setting follows the
documented open-time default. A direct write through `__p__commode` did
not change the behavior of the installed UCRT in the reference process.
[REQ-0143](req-0143-ms-stream-buffer.md) supplies the buffer-field query
used by the MSVC STL. `tools/test-msvc-wfc-filebuf.ps1`, run from the
matching Visual Studio developer prompt, verifies 17 WCRT imports and
uses the installed `basic_filebuf` to write, seek, peek and read. The
x86 and x64 probes ran successfully and the ARM64 probe linked. WCRT's
direct I/O backend exposes an empty buffer so the STL calls stdio.
[REQ-0144](req-0144-ms-debug-report.md) supplies WFC's narrow and wide
debug reports. Native x86 and x64 source, static and DLL consumers passed,
and ARM64 compiled and linked. Redirected report bytes, default modes and
return values matched the x64 Windows SDK debug UCRT, including wide
character output and overlong messages.
[REQ-0145](req-0145-ms-debug-heap.md) supplies WFC's three debug heap
imports. The Windows SDK debug UCRT and WCRT matched the tested byte
fills, reported sizes and allocation failures. Native x86 and x64
source, static and DLL probes also verified WCRT's ordinary allocator
interop and the reports for both damaged guards. ARM64 compiled and linked.
[REQ-0146](req-0146-ms-x86-libm.md) supplies the x86 Microsoft x87 and
SSE2 math calling conventions and `_controlfp_s`. Source, static and DLL
x86 probes passed. The installed x86 UCRT comparison matched `errno`
and results in 22 of 24 math cases. The two finite results differed by
one binary64 ULP. All 19 tested control-word outcomes matched.
The x86 Windows 2000 import gate passed.
[REQ-0147](req-0147-ms-x86-math-exception.md) supplies `_except1`. Native
x86 source, static and DLL tests exercised masked return values and an
unmasked Windows exception with a resumed result. All 41 masked and 18
unmasked observations matched the installed x86 UCRT, including `errno`,
math error callbacks, x87 controls and IEEE exception record fields.
Every distinct C runtime name in the controlled WFC matrix now appears
in the WCRT export table for its architecture. The totals are 149 on x86,
143 on x64 and 142 on ARM64.

The GNU WFC runners include WCRT's `<stdlib.h>` before the MinGW Windows
SDK headers. This establishes C linkage for the invalid-parameter routines
before `corecrt.h` redeclares them. The rebuilt x86 and x64 component and
CLI probes ran successfully, and the real ARM64 compiler probe linked.
With the WCRT debug DLLs from the native architecture workflow, the GCC
x86 and x64 distributions independently passed all 149 selected CLI tests
and built and ran a dynamically bundled BASIC program. [CLI and packaging evidence](evidence/wfc-cpp/wfc-native-cli-regression.json)

- The existing TinyCC static archive contains ELF64 objects, x64 stdcall-decorated
  API references, and `.pdata` unwind relocations that the GNU PE linker cannot
  use directly. Adding TinyCC's helper archive does not make that link pass.
  A GNU-compatible object/archive build and unwind qualification are still needed.
- The original standard-library probe failed on hidden wide-character declarations;
  REQ-0134 resolved that gap. The historical
  [assessment after wide support](evidence/wfc-cpp/standard-library-after-wide.json)
  identified missing narrow C99 interfaces; REQ-0135 now resolves those declarations
  and the `max_align_t` blocker, and the isolated probe compiles successfully.
- libstdc++ wrappers use `include_next`, so a simple `-I include` can skip WCRT
  and silently include MinGW's host C headers. The updated assessment excludes
  default header paths and explicitly orders C++ wrappers before WCRT and
  compiler built-ins. A production C++ toolchain must preserve that boundary.
- The [initial link-only assessment](evidence/wfc-cpp/standard-library-link-gap.json)
  identified `__imp__errno`, `__imp_rand_s` and `_tls_index`. The bounded
  runtime probe now resolves all three. The [rand_s qualification](req-0104-ms-rand-s.md)
  also passed for native x86 and x64 source, static and DLL consumers and the
  x86 Release Windows 2000 import audit.
- GCC's default x64 `long double` has 16-byte storage and 64 mantissa bits,
  while WCRT's Windows runtime uses the TinyCC binary64 long-double ABI. This
  is now checked by the wide C++ header contract. Other extended headers and the
  C++ runtime still need qualification under the same contract before adoption;
  passing the direct wide consumer does not qualify prebuilt libstdc++ binaries.
- The x86 and x64 GNU builds cover both the static and shared control
  configurations with Debug and Release WCRT. Native ARM64 coverage,
  broader component behavior, and the existing MSVC C++ binary ABI remain
  open.
- The file/regex link assessment identified the native wide filesystem family
  and MinGW numeric/stdio helpers. WCRT supplies the errno getter and setter,
  locale width, 64-bit stream and descriptor positioning, and bounded string lengths.
  [REQ-0109](req-0109-ms-wide-path.md) also supplies `_wfopen`, `_wmkdir`,
  `_wchdir`, `_wgetcwd`, `_wopen`, `_wstat64`, `_wchmod`, `_wutime64`
  and the GNU wide directory enumeration functions.
  Native x86 and x64 source and packaged consumers
  pass with Unicode fixtures. WCRT's x86 DLL import audit passes.
  A full libstdc++ build against WCRT and confirmation across WFC translation
  units remain open.
- Prebuilt Winpthreads still references Microsoft's `_setjmp`. The source-built
  archive supplies a matched WCRT pair and uses the thread adapters in
  [REQ-0106](req-0106-ms-thread-ex.md) and diagnostic adapters in
  [REQ-0107](req-0107-gnu-crt-diagnostics.md).

## Ordered implementation

1. Rebuild controlled x64 Debug/Release WFC inputs and inventory the full
   distributed binary set. Retain compiler identity, flags, binary hashes, and
   exact source/dependency revisions. Complete x86/ARM64 coverage using CI
   artifacts. Trace required DLLs and forwarded exports to close the graph.
2. Extend the verified bounded GCC/G++ C++20 DLL consumer. Prove C linkage,
   header parsing, object/import-library format, initialization and shutdown,
   allocation ownership, and exception unwinding before integrating WFC.
   Record Windows baseline and target architecture limits per toolchain.
3. Build the selected C++ runtime/standard library against WCRT rather than
   silently retaining its host CRT. Inventory its actual C and compiler helper
   dependencies. Keep the MSVC-binary compatibility backlog explicit wherever
   those artifacts must continue to work.
4. Assign requirements and behavioral/ABI tests to each missing import family.
   Prioritize allocator/errno boundaries, startup/on-exit/TLS, file/stream and
   locale contracts, then exception/RTTI and standard-library dependencies.
   An export-name match alone is insufficient, especially for `FILE`, exception
   objects, debug heap metadata, or data owned by another runtime.
5. Link and run representative WFC consumers, then the complete applicable
   WFC suite. Re-run WCRT regressions and the Windows 2000 x86 import gate.
   Close matrix rows only with retained evidence for the exact ABI/target.

## Inventory tooling

`tools/inventory-wfc-imports.py` uses Python's standard library and reads PE
files without loading or executing them. It supports PE32/PE32+, x86/x64/ARM64,
named and ordinal imports, ordinary imports, and RVA/legacy-VA delay imports.
Unmapped/truncated structures and unterminated tables fail the run before any
report is written. Inputs are explicit; the tool does not search the machine
for DLLs or assume an unknown provider is supplied by Windows.

From the WCRT repository, for example:

```powershell
python tools/inventory-wfc-imports.py `
  ../wfc/out/build/windows-x64-debug/Debug/wfc.exe `
  ../wfc/out/build/windows-x64-debug/Debug/wfcrt.dll `
  ../wfc/out/build/windows-x64-debug/Debug/wfcvbrun.dll `
  --source-revision (git -C ../wfc rev-parse HEAD) `
  --output output/wfc-imports
python -m unittest discover -s tests -p test_wfc_import_inventory.py
```

The command writes complete per-binary `imports.json` and `imports.csv` reports.
The retained matrix groups rows by architecture, module, symbol, and kind and
lists every inspected consumer; it omits absolute machine paths. A recorded
source revision is supplied context, not a binary provenance assertion.

The same inventory accepts repeatable `--provider` paths. It traces each
provider's imports, looks up exact names and ordinals for the importing
architecture, and follows forwarders. `--leaf-provider` resolves symbols and
forwarders within supplied operating-system DLLs while leaving their internal
dependencies to Windows. Repeatable `--module-alias NAME=DLL` options record
explicit API-set host bindings. Analyze each configuration separately when its
artifacts share module names. `dependency-graph.json` records the supplied
image identities, import chains and any missing module, missing export,
invalid forwarder or cycle. Resolution identifies providers by symbol, with
behavior and ABI qualification tracked by the runtime gates.

Ten synthetic-fixture tests cover direct and delay imports, both PE widths,
legacy delay addresses, ordinals, import-table fallback, malformed images,
provider classification, recursive export resolution, and CLI validation.
The six binaries in the initial x64 inventory agree with `dumpbin /imports`.
