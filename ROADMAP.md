# WCRT Roadmap

> **Status note (September 2026):** WCRT releases through 1.2.4 have been
> published. This document preserves the long-range standards and compatibility
> plan; its unchecked items are not a current release inventory. Use the
> [requirements index](docs/REQUIREMENTS.md) and executable test manifests for
> implemented status.

The WFC compatibility priority below takes precedence over the remaining
backlog, which is ordered by dependency and conformance level. Dates are omitted
until measured tranche history establishes reliable forecasts. The controlled
C99-to-1.0.0 estimates and quality plan are in
[`docs/C99-1.0-WORK-PLAN.md`](docs/C99-1.0-WORK-PLAN.md). A checked item means
the work is present, tested, documented, and passing the relevant release
gates—not merely started.

WCRT 1.1.0 was the first compatibility-focused minor release. Its selected
VC6-era Microsoft C and bounded POSIX scope, tranche order, exclusions, risks,
and acceptance criteria are defined in the
[`WCRT 1.1.0 Compatibility Roadmap`](docs/WCRT-1.1.0-ROADMAP.md). That release
selected a finite subset from the longer Microsoft track below; it did not
require completion of MS0--MS6 or advance the ISO C11 milestone.

## Priority #1 — C++ library compatibility for every WFC import

The [WFC compatibility work plan](docs/WFC-CPP-COMPATIBILITY.md) records the
initial binary import matrix, toolchain findings, and implementation order.
The controlled inventory spans x86, x64, and ARM64 Debug and Release builds.
The nine GNU WFC distribution binaries and WCRT passed the x86 and x64
Debug and Release import audits. The CLI, launcher, components, and native
dynamic packages ran with both WCRT configurations. The GCC compiler probe
passed on native Windows ARM64. WCRT exports every C runtime name in the
controlled inventory for the corresponding architecture. The full ARM64
distribution and compatibility with existing MSVC C++ binaries remain open.

- [ ] Inventory every import required by WFC and its C++ library dependencies,
      recording the required symbols, target architectures, calling conventions,
      and ABI contracts in a compatibility matrix.
- [ ] Add compatibility for every required import, including the C++ library
      and runtime support identified by that inventory. Track compiler-provided
      and OS-provided imports explicitly and verify that they resolve correctly.
- [x] Assess TinyCC's suitability for the required compilation and ABI contracts.
      If TinyCC is insufficient, prefer GCC/G++ for the C/C++ toolchain; document
      compiler/runtime interoperability and any remaining ABI gaps.
- [x] Keep this work on the dedicated `codex/wfc-cpp-library-compatibility`
      branch, including any required C++ compiler and build integration.
- [ ] Verify complete import resolution and build, link, and run representative
      WFC consumers against WCRT, with regression coverage and the applicable
      Windows 2000 import and architecture gates.

**Exit condition:** every import required by WFC has documented compatibility
and passing evidence, and WFC consumers build, link, and run with the selected
toolchain. This priority explicitly includes WFC-required C++ support beyond
the historical Microsoft C compatibility scope; it does not claim general
C++ ABI compatibility.

## Release gates for every milestone

Each standards milestone must satisfy all of these gates:

- [ ] Public headers compile cleanly as C with TinyCC.
- [ ] Debug and release library builds succeed with the supported TinyCC
      versions.
- [ ] Unit, regression, and integration tests pass on the primary Windows
      targets.
- [ ] The 32-bit compatibility build has no unconditional imports newer than
      Windows 2000.
- [ ] Supported architecture and operating-system combinations are tested or
      explicitly identified as community-tested.
- [ ] Implementation-defined and unspecified choices are documented.
- [ ] Known standard deviations are documented and reflected in the
      conformance matrix.
- [ ] Earlier completed milestones continue to pass their test suites.
- [ ] Source archives contain licensing notices and reproducible build
      instructions.

## Phase 0 — Bootstrap

Establish a runtime that can be built and tested before making a standards
conformance claim.

### Priority 0 — immediate

- [x] Add the minimal Microsoft-compatible `io.h` inclusion surface
      (REQ-0043) and implement the `<stdio.h>` `_fileno(FILE *stream)`
      interface (REQ-0044), with tests for the standard streams, opened files,
      invalid arguments, and compatibility with the WSP C logger.
- [ ] **In progress — WPM compatibility tranche:** WCRT now implements
      implementations carried by the latest tagged WPM release with WCRT
      requirements and implementations for `_stricmp`, `_strnicmp`,
      `fopen_s`, `strcpy_s`, `strncpy_s`, `sscanf_s`, `_utime32`, `_utime64`,
      `_stat64`, and the x86 `_stat` linker alias (REQ-0045 through REQ-0049);
      removing the corresponding WPM fallbacks remains.

- [ ] Adopt a GPL-3.0-or-later source-file notice policy.
- [x] Create the `include`, `wcrt`, `tests`, `tools`, and `docs` structure.
- [x] Pin the supported TinyCC package version. T6 selects
      `0.9.28-rc.1442+2474e1c2`, pins the release repository and trust key, and
      retains the exact packaged compiler identity per target.
- [x] Add deterministic static-library and test-executable builds.
- [ ] Define 32-bit x86 calling conventions, object format, symbol naming, and
      ABI boundaries.
- [ ] Define the strategy for x64 builds separately from the Windows 2000 x86
      compatibility target.
- [x] Add a minimal process startup/termination path and platform abstraction.
- [x] Provide the optional, separately selected WCRT console startup specified
      by REQ-0017 and verify it through TC-0017.
- [x] Provide the optional, separately selected WCRT GUI startup specified by
      REQ-0018 and verify it through TC-0018.
- [x] Add CI and repeatable local test scripts for supported Windows
      architectures.
- [x] Add enforced x86 import-table inspection against the Windows 2000 API
      allowlist for Debug and tagged Release DLLs.
- [x] Create conformance, implementation-defined behavior, and deviation
      documents; exact native Debug target cells now cite retained run
      `32027269426`, while the tagged optimized Release matrix and release
      gates remain explicitly R1 Unknown/Fail where applicable.

**Exit condition:** a trivial program can be compiled with TinyCC, linked with
WCRT, started, tested, and terminated on the baseline x86 target.

## Milestone 1 — C89 / C90

Deliver the first usable hosted-library baseline. Work should be divided into
independently testable header/function families.

- [x] Fundamental headers and types: `stddef.h`, `limits.h`, `float.h`,
      `stdarg.h`, `errno.h`, `assert.h`.
- [x] Character handling: `ctype.h`.
- [x] String and byte operations: `string.h`.
- [x] General utilities: `stdlib.h`, including conversion, allocation, search,
      sorting, environment, and process-control functions.
- [x] Input and output: `stdio.h`, including files, buffering, formatted I/O,
      and temporary files.
- [x] Time and date: `time.h`.
- [x] Localization: `locale.h`.
- [x] Signals: `signal.h`.
- [x] Non-local jumps: `setjmp.h`.
- [x] Mathematical functions and error behavior: `math.h`.
- [ ] Document text/binary stream mapping, newline behavior, path rules,
      locale scope, floating-point assumptions, and signal support on Windows.

**Exit condition:** the documented C89 hosted-library surface passes WCRT's
conformance suite and all common release gates.

## Milestone 2 — C99

Extend the C89 base without regressing its compatibility mode.

The ordered requirement backlog is maintained in
[`docs/C99-REQUIREMENTS.md`](docs/C99-REQUIREMENTS.md). Work proceeds in these
dependency groups:

Completion of Milestone 2, the common release gates, and a successful
release-readiness decision define the WCRT 1.0.0 boundary. C11 and the remaining
Microsoft CRT compatibility backlog are post-1.0 work.

### 2A — Fundamental types and compiler contracts

- [x] Add `stdbool.h` Boolean macros (REQ-0021).
- [x] Add `stdint.h` exact-, least-, fast-, pointer-, and maximum-width integer
      types, limits, and constant-expression macros (REQ-0022).
- [x] Extend `limits.h` for `long long` (REQ-0023) and extend `float.h` with the
      C99 evaluation and decimal-conversion model (REQ-0024).
- [x] Add `va_copy` to `stdarg.h` and audit C99 `restrict`-qualified public
      declarations without exposing C99 syntax in C89 mode (REQ-0025).
- [x] Add `iso646.h`, which C99 inherits from the C95 amendment (REQ-0026).
- [x] Establish TinyCC capability probes for every language/compiler facility
      required by public C99 headers, especially `_Bool`, `long long`,
      `restrict`, variadic macros, complex arithmetic, and type-generic macros.

### 2B — Extended integers and formatted I/O

- [ ] Add `inttypes.h`, including `intmax_t`/`uintmax_t`, format and scan
      macros, `imaxabs`, `imaxdiv`, `strtoimax`, `strtoumax`, `wcstoimax`, and
      `wcstoumax`.
- [ ] Extend `stdlib.h` with `_Exit`, `atoll`, `llabs`, `lldiv`, `strtof`,
      `strtold`, `strtoll`, and `strtoull` and their required error behavior.
- [ ] Complete C99 formatted output and input: `hh`, `ll`, `j`, `z`, and `t`
      length modifiers; `%a`/`%A`, `%F`, and applicable wide-character
      conversions; plus `vfscanf`, `vscanf`, and `vsscanf`.
  - [x] Implement and test `snprintf` and `vsnprintf` bounded output
        (REQ-0019 / TC-0019).
- [ ] Implement hexadecimal floating-point input/output and verify rounding,
      overflow, underflow, matching failure, and return-value behavior.

### 2C — Wide and multibyte library

- [ ] Add the complete C99 `wchar.h` and `wctype.h` surfaces, including wide
      streams, conversions, string operations, classification, and mappings.
- [ ] Define the initial conversion state, `mbstate_t`, state-dependent
      encodings, restartable conversions, and interaction with locale and
      stream orientation.
- [ ] Define and verify the `wchar_t` ABI and Windows UTF-16 interoperability
      on x86, x64, and ARM64.
- [ ] After those prerequisites pass, specify and implement a separately
      selected Unicode GUI startup object for `wWinMain`; do not alias it to
      the C89 `WinMain` startup object.

### 2D — Real, complex, and type-generic mathematics

- [ ] Extend `math.h` with float and long-double variants, classification and
      comparison macros, `HUGE_VALF`, `HUGE_VALL`, infinity/NaN support,
      `math_errhandling`, and all C99 real mathematical function families.
- [ ] Add `fenv.h` and document which exception flags, rounding modes, and
      environment operations Windows and TinyCC can implement on each
      architecture.
- [ ] Add `complex.h` types, constants, real/imaginary access, and all C99
      complex mathematical function families.
- [ ] Add `tgmath.h` only after the real and complex functions and TinyCC
      type-generic dispatch behavior are verified.

### 2E — Conformance closure

- [ ] Audit every C89 header for C99 additions and changed constraints,
      including formatting, conversion, locale, stream, and macro behavior.
- [ ] Publish a clause-level C99 conformance matrix that distinguishes required,
      optional, implementation-defined, compiler-blocked, and missing items.
- [ ] Test header self-containment, type widths, macro constant-expression
      properties, C89-mode isolation, ABI behavior, and backward compatibility
      on every supported target.

**Exit condition:** supported C99 library facilities pass their conformance
matrix, with unsupported optional facilities explicitly identified.

## Release 1.1.0 — VC6-era Microsoft and POSIX compatibility

Preserve the 1.0.0 C89/C99 baseline while adding two explicitly selected
profiles: an x86 VC6 C consumer/ABI profile and a bounded POSIX.1-2017 source
and behavioral profile. The work is ordered as contract and inventory; headers,
ABI, and packaging; shared descriptor/path/error internals; Microsoft and POSIX
families; then consumer and release closure.

- [ ] Freeze the VC6 and POSIX profile matrices and compatibility-selection
      ADR, including a migration decision for the existing x86 `_stat` alias.
- [ ] Prove public-header, x86 ABI, decorated-symbol, and DLL import-library
      compatibility with a retained genuine VC6 SP environment.
- [ ] Complete the selected Microsoft descriptor, file, directory, path,
      string, conversion, formatting, time, and metadata families.
- [ ] Complete the selected POSIX descriptor, file, directory, path, string,
      time, and process-identification families without leaking them into
      strict ISO modes.
- [ ] Add controlled VC6 and POSIX manifests, header/selector/ABI checks,
      differential behavior tests, descriptor/path failure and concurrency
      tests, and packaged-consumer tests on every applicable target.
- [ ] Extend Debug artifact completeness, native ARM64 execution, and tailored
      failure-backtrace verification to the new compatibility aggregates
      (`WSP-TEST-0016` through `WSP-TEST-0018`).
- [ ] Pass packaged VC6 and POSIX consumers, all 1.0 regression gates, the
      x86 Windows 2000 import audit, and the x86/x64/ARM64 shared-feature
      matrix.

**Exit condition:** every selected row in both compatibility profiles has a
requirement, passing evidence, and documented classification; packaged VC6 and
POSIX consumers build and run; and every applicable 1.0 release gate remains
green. See the detailed 1.1.0 roadmap for the authoritative release boundary.

The initial AI-assisted rough-order estimate is 170–271 outcome-oriented
prompts and 5.00M–8.35M gross model tokens, with a management reserve of 34–55
prompts and 1.25M–2.10M tokens. The recommended execution method is a
requirement-first, test-driven agent loop using differential VC6/POSIX oracles,
GPT-5.6 Sol for ABI/design/review/release decisions, Terra for bounded
implementation and tests, and Luna only for mechanically verifiable inventory
work. Budget exhaustion requires replanning and never waives a release gate.

## Milestone 3 — C11

Add C11 library facilities, accounting carefully for compiler and operating
system capabilities.

- [ ] Add `stdalign.h`, `stdatomic.h`, `stdnoreturn.h`, `threads.h`, and
      `uchar.h` surfaces where implementable.
- [ ] Implement aligned allocation and C11 allocation requirements.
- [ ] Implement bounds-checking interfaces only under their optional Annex K
      contract; do not imply Annex K support merely by exposing similarly named
      extensions. The complete implementation is deferred to the post-roadmap
      Annex K work package below so that it follows the currently planned C23
      and Microsoft compatibility work.
- [ ] Implement UTF-16/UTF-32 character conversion facilities.
- [ ] Define atomic guarantees by architecture and TinyCC capability.
- [ ] Implement C11 threads over Windows synchronization primitives with
      runtime fallbacks where newer APIs are optional.
- [ ] Implement thread-local runtime state needed by `errno`, locales, streams,
      and other library facilities.

**Exit condition:** the supported C11 library profile, atomic guarantees, and
threading behavior are tested and documented per architecture.

## Milestone 4 — C17

C17 primarily corrects and clarifies C11, so this milestone emphasizes defect
resolution and stability rather than API volume.

- [ ] Audit C11 behavior against corrections incorporated into C17.
- [ ] Add regression tests for all applicable defect reports.
- [ ] Resolve or document every known C11-era conformance deviation.
- [ ] Revalidate atomics, threads, floating-point behavior, and wide-character
      conversion across supported targets.
- [ ] Freeze the stable compatibility and ABI policy for the 1.x line.

**Exit condition:** the C17 conformance matrix has no undocumented deviation
and all earlier compatibility modes remain green.

## Milestone 5 — C23

Implement C23 as compiler support and final standard requirements become
available in the supported TinyCC baseline.

- [ ] Inventory C23 library additions, removals, deprecations, and changed
      semantics against the adopted standard text.
- [ ] Add new headers and library interfaces supported by the target toolchain.
- [ ] Implement checked integer arithmetic and other new utility facilities.
- [ ] Implement new bit-manipulation facilities and exact-width type behavior
      where the platform representation permits them.
- [ ] Update character, Unicode, formatting, time, and mathematical facilities
      for C23 requirements.
- [ ] Define behavior for interfaces removed or deprecated by C23 while
      preserving older compatibility modes.
- [ ] Add capability-based fallbacks for incomplete TinyCC C23 language
      support; keep compiler gaps distinct from runtime conformance gaps.

**Exit condition:** WCRT publishes a tested C23 support profile and explicitly
classifies every omitted, optional, or compiler-blocked facility.

## Parallel track — Microsoft CRT source compatibility

This track provides documented Microsoft CRT extensions needed by Windows C
programs without weakening ISO C behavior. It may advance alongside the
standards milestones when its dependencies are complete. Each interface shall
be isolated behind a Microsoft-compatibility selection, assigned its own
requirement and tests, and classified as source, ABI, or behavioral
compatibility.

The target is a documented, versioned source-compatibility profile—not a
drop-in replacement for `msvcrt.dll`, `ucrtbase.dll`, or private Visual C++
runtime internals. C++ runtime, compiler exception machinery, undocumented
symbols, and bug-for-bug compatibility remain out of scope unless separately
approved. The Priority #1 WFC work above is the approved exception for the
C++ library and runtime support required by WFC imports.

### MS0 — Compatibility contract and inventory

- [ ] Select and record the Microsoft documentation and Windows SDK/UCRT
      version used as the compatibility baseline.
- [ ] Inventory public Microsoft C runtime headers, functions, macros, types,
      globals, aliases, deprecations, and architecture-specific exports.
- [ ] Publish a compatibility matrix distinguishing implemented, planned,
      intentionally unsupported, compiler-provided, and OS-provided items.
- [ ] Define compatibility-mode selection, naming, calling conventions, symbol
      decoration, data model, `errno`/`_doserrno` mapping, invalid-parameter
      behavior, and interaction with ISO language-edition modes.
- [ ] Require Windows 2000 x86 import inspection for every compatible facility;
      newer APIs must use runtime detection and an acceptable fallback.

### MS1 — Common formatting, strings, paths, and conversions

- [x] **Immediate WPM dependency:** implement `_stricmp`, `_strnicmp`,
      `strcpy_s`, and `strncpy_s` (REQ-0045 and REQ-0047).

- [ ] Complete narrow and wide Microsoft formatted-I/O families, including
      `_scprintf`, `_vscprintf`, `_snscanf`, count-output policy, Microsoft
      length modifiers, and explicitly selected legacy semantics.
  - [x] Implement and test legacy `_snprintf` and `_vsnprintf`
        (REQ-0020 / TC-0020).
- [ ] Add documented secure formatting and scanning families (`*_s`) under the
      Microsoft contract, separately from ISO Annex K support.
- [ ] Add commonly used string and memory extensions: case-insensitive
      comparison, duplication, reversal, case conversion, tokenization,
      collation, bounded helpers, and their wide-character variants.
- [ ] Add integer-to-text and extended text-to-integer families, including
      `_itoa`, `_ltoa`, `_i64toa`, unsigned variants, `_atoi64`, `_strtoi64`,
      and `_strtoui64`, with secure variants where documented.
- [ ] Add drive, directory, and path construction/decomposition interfaces,
      including `_fullpath`, `_makepath`, `_splitpath`, and their secure and
      wide-character forms.

### MS2 — Files, descriptors, directories, and filesystem metadata

- [x] **Immediate WPM dependency:** implement `fopen_s` and `sscanf_s`
      (REQ-0046), `_utime32` and `_utime64` (REQ-0048), and `_stat64` plus the
      linker-compatible x86 `_stat` alias (REQ-0049).

- [ ] Complete the `io.h` low-level descriptor surface beyond the Phase 0
      `_fileno` baseline, including `_open`, `_close`, `_read`, `_write`,
      `_lseek`, `_tell`, `_commit`, `_dup`, `_dup2`, `_pipe`, `_isatty`,
      `_setmode`, and handle conversion.
- [ ] Add `fcntl.h`/`share.h` flags and sharing semantics with explicit Windows
      handle, text/binary translation, inheritance, and append behavior.
- [ ] Add `direct.h` directory and current-drive functions in narrow and wide
      forms.
- [ ] Add Microsoft `sys/stat.h`, `sys/types.h`, `_findfirst`/`_findnext`,
      file-length, access, chmod, unlink, rename, and temporary-name families,
      including 32/64-bit time and file-size variants.
- [ ] Add remaining Microsoft stream extensions such as `_fdopen`, `_fsopen`,
      `_wfopen`, `_wfreopen`, locking, flushing, mode control, and wide
      temporary-file functions.

### MS3 — Processes, environment, and runtime startup state

- [ ] Add `process.h` `_exec*`, `_spawn*`, `_cwait`, `_getpid`, `_popen`, and
      `_pclose` families with documented quoting, environment, descriptor
      inheritance, wait, and error behavior.
- [ ] Add narrow and wide environment mutation/access interfaces, including
      `_putenv`, `_wputenv`, `_dupenv_s`, environment globals, and accessors.
- [ ] Add documented startup globals and accessors such as `__argc`, `__argv`,
      `__wargv`, `_environ`, `_wenviron`, `_pgmptr`, `_wpgmptr`, `_fmode`, and
      `_commode` where consistent with the selected WCRT startup object.
- [ ] Add `onexit`/`_onexit`, `_cexit`, `_c_exit`, abort/report controls, and
      invalid-parameter handlers with deterministic multithreaded behavior.
- [ ] Keep console, `WinMain`, and `wWinMain` startup variants separately
      selectable; compatibility globals shall reflect the selected startup
      path rather than introduce an unconditional entry point.

### MS4 — Allocation, locale, time, search, and mathematics

- [ ] Add `malloc.h` aligned allocation, reallocation, offset allocation,
      size-query, stack-allocation, and heap-inspection interfaces with
      documented ownership and overflow behavior.
- [ ] Add Microsoft locale objects and per-thread locale control, including
      `_create_locale`, `_free_locale`, `_configthreadlocale`, and `_l`
      function variants after the ISO locale model is complete.
- [ ] Add Microsoft date/time extensions, including `_mkgmtime`, timezone and
      daylight accessors, secure conversion functions, and explicit 32/64-bit
      time variants.
- [ ] Add Microsoft search/sort extensions such as `qsort_s`, `bsearch_s`,
      `_lfind`, and `_lsearch`, preserving Microsoft callback conventions.
- [ ] Add documented Microsoft floating-point control, status, classification,
      and non-ISO mathematical functions only after the C99 `fenv.h` and
      `math.h` requirements establish the architecture model.

### MS5 — Multithreaded CRT behavior

- [ ] Implement `_beginthread`, `_beginthreadex`, `_endthread`, and
      `_endthreadex` over the WCRT threading/platform layer; document handle
      ownership and why raw `CreateThread` may bypass CRT initialization.
- [ ] Make `errno`, `_doserrno`, locale state, multibyte conversion state,
      `strtok`-family state, temporary buffers, invalid-parameter handlers, and
      other required runtime data correctly thread-local or synchronized.
- [ ] Define stream, heap, environment, exit-handler, and locale locking and
      verify deadlock, recursive-entry, teardown, and process-exit behavior.
- [ ] Validate compatibility on x86, x64, and ARM64, with runtime fallbacks for
      synchronization APIs unavailable on the Windows 2000 x86 baseline.

### MS6 — Compatibility closure

- [ ] Build representative open-source Windows C consumers against WCRT's
      compatibility mode without source patches and record all exclusions.
- [ ] Add header self-containment, symbol/export, ABI, negative, concurrency,
      and ISO-mode-isolation tests for every compatibility family.
- [ ] Verify that Microsoft aliases and secure functions never silently change
      the corresponding ISO function's contract.
- [ ] Publish the supported Microsoft CRT profile and freeze its compatibility
      and deprecation policy for the first release that claims the complete
      selected Microsoft profile.

**Exit condition:** every interface in the selected Microsoft CRT profile has
a requirement, verification evidence, compatibility classification, and
documented deviation; private and unsupported interfaces are explicitly
listed, and all applicable ISO and legacy-Windows gates remain green.

## Platform validation matrix

- [x] Cross-build implemented C89 requirements as PE/COFF ARM64 with TinyCC.
- [x] Execute the C89 behavioral suite on a native Windows ARM64 GitHub runner.

The exact matrix will be fixed during bootstrap. The intended tiers are:

| Target | Architecture | Validation level |
| --- | --- | --- |
| Windows 2000 | x86 | Baseline compatibility |
| Windows XP / Server 2003 | x86 | Legacy regression |
| Windows Vista / 7 / 8.x | x86 and applicable x64 | Compatibility regression |
| Windows 10 / 11 | x86 where supported, x64, ARM64 | Primary development and release |

Native testing is preferred. Emulators and virtual machines may supplement but
must not silently replace platform validation. Windows editions that cannot run
a given architecture are outside that architecture's test row.

## Beyond C23

After the C23 milestone, likely work includes performance tuning, fuzzing,
hardening, additional architectures, improved diagnostics, packaging, and
carefully namespaced extensions. None of these should weaken standards
conformance or the documented legacy-Windows compatibility contract.

## Post-roadmap work package — Complete Annex K

After the currently planned standards and Microsoft compatibility work, add a
complete, separately selected implementation of the optional bounds-checking
interfaces. Use ISO/IEC 9899:2011 Annex K, as corrected through C17, as the
initial frozen contract. Reconcile C23 changes before making a claim against
the newer edition.

This work package is not part of the WCRT 1.1.0 release floor. Existing
Microsoft secure-CRT interfaces remain compatibility extensions and are not
Annex K evidence until they pass the Annex K requirements and tests.

### AK0 — Contract, selection, and ABI policy

- [ ] Inventory all 68 Annex K functions and the associated types, macros,
      feature-selection rules, runtime constraints, and defect resolutions.
- [ ] Adopt an ADR for `__STDC_WANT_LIB_EXT1__`, `__STDC_LIB_EXT1__`, strict
      ISO header isolation, `errno_t`, `rsize_t`, `RSIZE_MAX`,
      `constraint_handler_t`, `L_tmpnam_s`, and `TMP_MAX_S`.
- [ ] Resolve source and binary conflicts between Annex K and Microsoft
      interfaces before assigning public symbols. At minimum, address the
      incompatible `qsort_s`, `gmtime_s`, `localtime_s`, formatted-output,
      callback, return-type, argument-order, and `_TRUNCATE` contracts.
- [ ] Define whether Annex K and Microsoft compatibility can be selected
      together. Reject ambiguous declarations or ABIs at compile time rather
      than silently choosing one contract.
- [ ] Allocate controlled requirements and test cases only after the contract
      and compatibility migration policy are approved.

**Exit condition:** every Annex K name has one selected contract, public-header
rule, ABI owner, requirement destination, and test destination; no Microsoft
compatibility claim is reused as Annex K evidence without verification.

### AK1 — Runtime-constraint foundation

- [ ] Implement `set_constraint_handler_s`, `abort_handler_s`, and
      `ignore_handler_s`, including the implementation-defined default handler.
- [ ] Specify handler replacement, reentrancy, recursion, concurrency,
      diagnostics, and interaction with process termination and the Microsoft
      invalid-parameter policy.
- [ ] Centralize null, size, overlap, `RSIZE_MAX`, destination-clearing, and
      handler-invocation checks so all Annex K families apply one policy.
- [ ] Add direct and indirect tests for every runtime-constraint outcome,
      including a returning handler and a terminating handler.

**Exit condition:** the common constraint machinery is documented,
thread-safe under the supported runtime model, and proven by tests that do not
depend on any one string or I/O function.

### AK2 — Memory and narrow strings

- [ ] Implement `memcpy_s`, `memmove_s`, `strcpy_s`, `strncpy_s`, `strcat_s`,
      `strncat_s`, `strtok_s`, `memset_s`, `strerror_s`, `strerrorlen_s`, and
      `strnlen_s` under the Annex K contract.
- [ ] Preserve `memset_s` stores against dead-store elimination and verify the
      supported TinyCC optimization modes.
- [ ] Test exact and insufficient capacities, zero and excessive sizes,
      overlap, null pointers, truncation differences, destination clearing,
      token state, and strict isolation from Microsoft `_TRUNCATE` behavior.

**Exit condition:** all eleven `<string.h>` interfaces pass presence,
behavioral, constraint-handler, optimization, and regression tests.

### AK3 — General utilities and time

- [ ] Implement `getenv_s`, `bsearch_s`, `qsort_s`, `wctomb_s`, `mbstowcs_s`,
      `wcstombs_s`, `asctime_s`, `ctime_s`, `gmtime_s`, and `localtime_s`.
- [ ] Verify Annex K comparator context placement and return behavior without
      reusing the incompatible Microsoft `qsort_s` ABI.
- [ ] Test locale and conversion state, invalid sequences, environment races,
      time ranges, destination bounds, and the Annex K argument order and
      return values for broken-down time conversion.

**Exit condition:** the `<stdlib.h>` conversion/search/environment functions
and all four `<time.h>` functions pass the selected locale, concurrency, and
supported-target matrix.

### AK4 — Narrow input/output

- [ ] Implement `tmpfile_s`, `tmpnam_s`, `fopen_s`, `freopen_s`, `fprintf_s`,
      `fscanf_s`, `printf_s`, `scanf_s`, `snprintf_s`, `sprintf_s`, `sscanf_s`,
      `vfprintf_s`, `vfscanf_s`, `vprintf_s`, `vscanf_s`, `vsnprintf_s`,
      `vsprintf_s`, `vsscanf_s`, and `gets_s`.
- [ ] Refactor the existing formatter and scanner engines so ordinary ISO,
      Microsoft secure-CRT, and Annex K entry points share parsing only where
      their observable contracts agree.
- [ ] Verify `%n` rejection, null format and `%s` arguments, secure scan buffer
      sizes, encoding errors, partial I/O, destination clearing, temporary-file
      uniqueness, exclusive file semantics, and every `va_list` wrapper.

**Exit condition:** all nineteen `<stdio.h>` interfaces pass format-matrix,
failure-injection, stream-state, file-lifetime, handler, and regression tests.

### AK5 — Wide input/output, strings, and conversions

- [ ] Implement `fwprintf_s`, `fwscanf_s`, `snwprintf_s`, `swprintf_s`,
      `swscanf_s`, `vfwprintf_s`, `vfwscanf_s`, `vsnwprintf_s`, `vswprintf_s`,
      `vswscanf_s`, `vwprintf_s`, `vwscanf_s`, `wprintf_s`, and `wscanf_s`.
- [ ] Implement `wcscpy_s`, `wcsncpy_s`, `wmemcpy_s`, `wmemmove_s`,
      `wcscat_s`, `wcsncat_s`, `wcstok_s`, and `wcsnlen_s`.
- [ ] Implement `wcrtomb_s`, `mbsrtowcs_s`, and `wcsrtombs_s` against the
      documented Windows UTF-16 ABI and WCRT conversion-state model.
- [ ] Test element-versus-byte capacities, surrogate and invalid-sequence
      behavior, orientation, locale, overlap, restartable conversion state,
      secure scan sizes, and parity with the applicable narrow constraints.

**Exit condition:** all twenty-five `<wchar.h>` interfaces pass the complete
wide format, string, conversion, constraint, ABI, and target matrix.

### AK6 — Conformance and release closure

- [ ] Publish a clause-level Annex K matrix covering all 68 functions and all
      required types, macros, handlers, selection rules, and documented
      implementation-defined behavior.
- [ ] Run strict-ISO absence, Annex K presence, Microsoft compatibility,
      incompatible-profile, static/DLL export, x86 ABI, x64, ARM64, Windows
      2000 import, optimization, concurrency, fuzz, and failure-injection
      suites.
- [ ] Build representative Annex K consumers and verify that Microsoft secure
      consumers retain their documented profile without an ABI collision.
- [ ] Complete independent review, security review, release-readiness, and WSP
      closeout records before defining `__STDC_LIB_EXT1__` in a release.

**Exit condition:** every Annex K matrix row is Pass or explicitly outside the
claimed edition, all earlier ISO and compatibility suites remain green, and
the release exposes `__STDC_LIB_EXT1__` only when the complete selected claim
is supported by retained evidence.

### Rough-order effort

For one experienced maintainer, estimate 12--20 engineer-weeks: 1--2 weeks
for AK0--AK1, 1--2 for AK2, 2--3 for AK3, 2--4 for AK4, 3--5 for AK5, and
3--5 for cross-family conformance, documentation, review, and target closure.
This is a planning estimate, not a delivery commitment. Any decision to
support simultaneous Microsoft and Annex K profiles, or any required
formatter, scanner, locale, or thread-state redesign, requires replanning.
