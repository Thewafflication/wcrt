# Requirements Index

WCRT assigns independently numbered requirement documents to each public
standard-library conformance unit and to project-wide quality or platform
requirements. C89 clause numbers annotate Clause 4 of the late ANSI X3J11 C89
draft where applicable:

<https://bohr.wlu.ca/hfan/cp264/references/c89-draft.html>

Any difference from ANSI X3.159-1989 or ISO/IEC 9899:1990 shall be resolved in
`docs/c89-deviations.md` before a conformance claim is made.

Requirement records follow the pinned WSP requirement format. WCRT tailors
WSP's atomic-record convention by treating each public C89 conformance unit as
one stable requirement whose individually verifiable obligations are listed in
its singular **Requirement** section. See the [WSP adoption record](WSP-ADOPTION.md)
and [project test strategy](TEST-STRATEGY.md).

| Requirement | Test case | Header | Draft clause | Scope |
| --- | --- | --- | --- | --- |
| [REQ-0001](req-0001-assert.md) | [TC-0001](tc-0001-assert.tex) | `<assert.h>` | §4.2 | Diagnostics |
| [REQ-0002](req-0002-ctype.md) | [TC-0002](tc-0002-ctype.tex) | `<ctype.h>` | §4.3 | Character handling |
| [REQ-0003](req-0003-errno.md) | [TC-0003](tc-0003-errno.tex) | `<errno.h>` | §4.1.3 | Error reporting |
| [REQ-0004](req-0004-float.md) | [TC-0004](tc-0004-float.tex) | `<float.h>` | §4.1.4 | Floating-point limits |
| [REQ-0005](req-0005-limits.md) | [TC-0005](tc-0005-limits.tex) | `<limits.h>` | §4.1.4 | Integer limits |
| [REQ-0006](req-0006-locale.md) | [TC-0006](tc-0006-locale.tex) | `<locale.h>` | §4.4 | Localization |
| [REQ-0007](req-0007-math.md) | [TC-0007](tc-0007-math.tex) | `<math.h>` | §4.5 | Mathematics |
| [REQ-0008](req-0008-setjmp.md) | [TC-0008](tc-0008-setjmp.tex) | `<setjmp.h>` | §4.6 | Non-local jumps |
| [REQ-0009](req-0009-signal.md) | [TC-0009](tc-0009-signal.tex) | `<signal.h>` | §4.7 | Signals |
| [REQ-0010](req-0010-stdarg.md) | [TC-0010](tc-0010-stdarg.tex) | `<stdarg.h>` | §4.8 | Variable arguments |
| [REQ-0011](req-0011-stddef.md) | [TC-0011](tc-0011-stddef.tex) | `<stddef.h>` | §4.1.5 | Common definitions |
| [REQ-0012](req-0012-stdio.md) | [TC-0012](tc-0012-stdio.tex) | `<stdio.h>` | §4.9 | Input/output |
| [REQ-0013](req-0013-stdlib.md) | [TC-0013](tc-0013-stdlib.tex) | `<stdlib.h>` | §4.10 | General utilities |
| [REQ-0014](req-0014-string.md) | [TC-0014](tc-0014-string.tex) | `<string.h>` | §4.11 | String handling |
| [REQ-0015](req-0015-time.md) | [TC-0015](tc-0015-time.tex) | `<time.h>` | §4.12 | Date and time |
| [REQ-0016](req-0016-source-documentation.md) | [TC-0016](tc-0016-source-documentation.tex) | All project-owned C sources | N/A | Doxygen documentation and 80-column limit |
| [REQ-0017](req-0017-optional-console-startup.md) | [TC-0017](tc-0017-optional-console-startup.tex) | Static console startup | N/A | Optional WCRT-owned PE entry point |
| [REQ-0018](req-0018-optional-gui-startup.md) | [TC-0018](tc-0018-optional-gui-startup.tex) | Static GUI startup | N/A | Optional WCRT-owned `WinMain` PE entry point |

## C99 extensions

These requirements extend the C89 baseline. A proposed extension is not part
of WCRT's implemented conformance claim until its requirement and verification
record are accepted and its tests pass.

The dependency-ordered inventory and proposed identifiers for the remaining
C99 work are maintained in the
[C99 requirements backlog](C99-REQUIREMENTS.md). Planned identifiers do not
become controlled requirements, and do not enter the traceability baseline,
until their requirement and verification records are added.

| Requirement | Test case | Header | C99 clause | Scope |
| --- | --- | --- | --- | --- |
| [REQ-0019](req-0019-stdio-bounded-format.md) | [TC-0019](tc-0019-stdio-bounded-format.tex) | `<stdio.h>` | §7.19.6.5, §7.19.6.12 | `snprintf` and `vsnprintf` bounded formatted output |
| [REQ-0021](req-0021-stdbool.md) | [TC-0021](tc-0021-stdbool.tex) | `<stdbool.h>` | §6.2.5, §6.3.1.2, §7.16 | Boolean type and values |
| [REQ-0022](req-0022-stdint.md) | [TC-0022](tc-0022-stdint.tex) | `<stdint.h>` | §7.18 | Integer types, limits, and constants |
| [REQ-0023](req-0023-limits-long-long.md) | [TC-0023](tc-0023-limits-long-long.tex) | `<limits.h>` | §5.2.4.2.1, §7.10 | `long long` limits |
| [REQ-0024](req-0024-float-c99.md) | [TC-0024](tc-0024-float-c99.tex) | `<float.h>` | §5.2.4.2.2, §7.7 | Floating-point characteristics |
| [REQ-0025](req-0025-va-copy-restrict.md) | [TC-0025](tc-0025-va-copy-restrict.tex) | `<stdarg.h>`, public headers | §6.7.3, §7.15 | `va_copy` and `restrict` contracts |
| [REQ-0026](req-0026-iso646.md) | [TC-0026](tc-0026-iso646.tex) | `<iso646.h>` | §7.9 | Alternative operator spellings |
| [REQ-0027](req-0027-inttypes.md) | [TC-0027](tc-0027-inttypes.tex) | `<inttypes.h>` | §7.8 | Greatest-width integer interfaces |
| [REQ-0028](req-0028-stdlib-c99.md) | [TC-0028](tc-0028-stdlib-c99.tex) | `<stdlib.h>` | §7.20 | C99 general utilities |
| [REQ-0029](req-0029-stdio-c99-format.md) | [TC-0029](tc-0029-stdio-c99-format.tex) | `<stdio.h>` | §7.19.6.1 | C99 narrow formatted output |
| [REQ-0030](req-0030-stdio-c99-scan.md) | [TC-0030](tc-0030-stdio-c99-scan.tex) | `<stdio.h>` | §7.19.6.2, §7.19.6.9, §7.19.6.11, §7.19.6.14 | C99 narrow formatted input |
| [REQ-0031](req-0031-wchar.md) | [TC-0031](tc-0031-wchar.tex) | `<wchar.h>`, `<inttypes.h>` | §7.24, §7.8.2 | Wide I/O, conversion, strings, numeric text, and time |
| [REQ-0032](req-0032-wctype.md) | [TC-0032](tc-0032-wctype.tex) | `<wctype.h>` | §7.25 | Wide classification, descriptors, and mappings |
| [REQ-0033](req-0033-windows-utf16-abi.md) | [TC-0033](tc-0033-windows-utf16-abi.tex) | Wide types and streams | §7.17, §7.24.1, §7.24.6, §7.25.1 | Windows UTF-16 and wide-character ABI |
| [REQ-0035](req-0035-real-math.md) | [TC-0035](tc-0035-real-math.tex) | `<math.h>` | §7.12 | Complete C99 real mathematics and inquiry macros |
| [REQ-0036](req-0036-fenv.md) | [TC-0036](tc-0036-fenv.tex) | `<fenv.h>` | §7.6 | Flags, rounding control, and saved environments |
| [REQ-0037](req-0037-complex.md) | [TC-0037](tc-0037-complex.tex) | `<complex.h>` | §7.3 | Complex types, constants, accessors, and complete function families; selected TinyCC 1442 exact native Debug x86/x64/ARM64 Pass |
| [REQ-0038](req-0038-tgmath.md) | [TC-0038](tc-0038-tgmath.tex) | `<tgmath.h>` | §7.22 | Complete type-generic dispatch; selected TinyCC 1442 exact native Debug x86/x64/ARM64 Pass |
| [REQ-0039](req-0039-numeric-text.md) | [TC-0039](tc-0039-numeric-text.tex) | `<stdlib.h>`, `<stdio.h>` | §7.19.6, §7.20.1.3 | Narrow numeric text interchange allocation |
| [REQ-0040](req-0040-existing-header-audit.md) | [TC-0040](tc-0040-existing-header-audit.tex) | C89 header/runtime families | §7.1--§7.25 | Existing-header C99 integration audit |
| [REQ-0041](req-0041-c99-conformance-profile.md) | [TC-0041](tc-0041-c99-conformance-profile.tex) | All standard headers | §7.1--§7.25, Annex J | Clause-level conformance profile |
| [REQ-0042](req-0042-c99-compatibility-validation.md) | [TC-0042](tc-0042-c99-compatibility-validation.tex) | Whole product | §7.1.2, §7.1.4 | Header, ABI, regression, build, and target validation |

## Microsoft compatibility extensions

These nonstandard interfaces are isolated from the ISO conformance units so
that compatibility behavior cannot alter a standard function's contract.

| Requirement | Test case | Header | Source | Scope |
| --- | --- | --- | --- | --- |
| [REQ-0020](req-0020-ms-stdio-bounded-format.md) | [TC-0020](tc-0020-ms-stdio-bounded-format.tex) | `<stdio.h>` | Microsoft CRT | `_snprintf` and `_vsnprintf` legacy bounded output |
| [REQ-0043](req-0043-ms-io-header.md) | [TC-0043](tc-0043-ms-io-header.tex) | `<io.h>` | Microsoft CRT | Minimal low-level I/O header baseline |
| [REQ-0044](req-0044-ms-fileno.md) | [TC-0044](tc-0044-ms-fileno.tex) | `<stdio.h>` | Microsoft CRT | Stream-to-file-descriptor mapping |
| [REQ-0045](req-0045-ms-case-insensitive-string.md) | [TC-0045](tc-0045-ms-case-insensitive-string.tex) | `<string.h>` | Microsoft CRT | `_stricmp` and `_strnicmp` |
| [REQ-0046](req-0046-ms-secure-stdio.md) | [TC-0046](tc-0046-ms-secure-stdio.tex) | `<stdio.h>` | Microsoft secure CRT | `fopen_s` and `sscanf_s` |
| [REQ-0047](req-0047-ms-secure-string-copy.md) | [TC-0047](tc-0047-ms-secure-string-copy.tex) | `<string.h>` | Microsoft secure CRT | `strcpy_s`, `strncpy_s`, and `strcat_s` |
| [REQ-0048](req-0048-ms-utime.md) | [TC-0048](tc-0048-ms-utime.tex) | `<sys/utime.h>` | Microsoft CRT | `_utime32` and `_utime64` |
| [REQ-0049](req-0049-ms-stat.md) | [TC-0049](tc-0049-ms-stat.tex) | `<sys/stat.h>` | Microsoft CRT | `_stat64` and x86 `_stat` ABI alias |
| [REQ-0053](req-0053-ms-string-transform.md) | [TC-0053](tc-0053-ms-string-transform.tex) | `<string.h>` | Microsoft CRT | In-place case conversion and reversal |
| [REQ-0054](req-0054-ms-strdup.md) | [TC-0054](tc-0054-ms-strdup.tex) | `<string.h>` | Microsoft CRT | Allocating narrow-string duplication |
| [REQ-0055](req-0055-ms-string-set.md) | [TC-0055](tc-0055-ms-string-set.tex) | `<string.h>` | Microsoft CRT | In-place bounded character replacement |
| [REQ-0056](req-0056-ms-integer-string.md) | [TC-0056](tc-0056-ms-integer-string.tex) | `<stdlib.h>` | Microsoft CRT | Integer-to-string radix conversions |
| [REQ-0057](req-0057-ms-memory-case.md) | [TC-0057](tc-0057-ms-memory-case.tex) | `<string.h>` | Microsoft CRT | Case-insensitive memory comparison |
| [REQ-0062](req-0062-ms-unlink.md) | [TC-0062](tc-0062-ms-unlink.tex) | `<io.h>` | Microsoft CRT | Filesystem-name removal |
| [REQ-0063](req-0063-ms-access.md) | [TC-0063](tc-0063-ms-access.tex) | `<io.h>` | Microsoft CRT | Path accessibility checks |
| [REQ-0064](req-0064-ms-mkdir.md) | [TC-0064](tc-0064-ms-mkdir.tex) | `<direct.h>`, `<stdlib.h>` | Microsoft CRT | Directory creation, current directory, and absolute paths |

## POSIX compatibility extensions

These interfaces form a bounded Windows portability layer selected with
`WCRT_POSIX`. WCRT does not define `_POSIX_VERSION` or claim that the platform
conforms to POSIX.1-2017.

| Requirement | Test case | Header | Source | Scope |
| --- | --- | --- | --- | --- |
| [REQ-0050](req-0050-posix-selection-errno.md) | [TC-0050](tc-0050-posix-selection-errno.tex) | `<errno.h>`, `<time.h>` | POSIX and Microsoft/TinyCC ABI | Explicit selection, error names, strict isolation, and time-type interoperation |
| [REQ-0051](req-0051-posix-stat-utime.md) | [TC-0051](tc-0051-posix-stat-utime.tex) | `<sys/types.h>`, `<sys/stat.h>`, `<utime.h>` | POSIX.1-2017 | Typed `stat` and `utime` Windows adapters |
| [REQ-0052](req-0052-posix-dirent.md) | [TC-0052](tc-0052-posix-dirent.tex) | `<dirent.h>` | POSIX.1-2017 | Directory enumeration and stream lifetime adapters |
| [REQ-0058](req-0058-posix-strings.md) | [TC-0058](tc-0058-posix-strings.tex) | `<strings.h>` | POSIX.1-2017 | Selected case-insensitive string comparison |
| [REQ-0059](req-0059-posix-strdup.md) | [TC-0059](tc-0059-posix-strdup.tex) | `<string.h>` | POSIX.1-2017 | Selected allocated string duplication |
| [REQ-0060](req-0060-posix-getpid.md) | [TC-0060](tc-0060-posix-getpid.tex) | `<sys/types.h>`, `<unistd.h>` | POSIX.1-2017 | Selected process identification |
| [REQ-0061](req-0061-posix-unlink.md) | [TC-0061](tc-0061-posix-unlink.tex) | `<unistd.h>` | POSIX.1-2017 with Windows mapping | Selected filesystem-name removal |
| [REQ-0065](req-0065-posix-access-mkdir.md) | [TC-0065](tc-0065-posix-access-mkdir.tex) | `<unistd.h>`, `<stdlib.h>`, `<sys/stat.h>` | POSIX.1-2017 with Windows mapping | Selected access, creation, current directory, and absolute paths |
| [REQ-0066](req-0066-posix-gettimeofday.md) | [TC-0066](tc-0066-posix-gettimeofday.tex) | `<sys/time.h>` | POSIX.1-2017 with Windows mapping | Selected microsecond wall-clock time |
| [REQ-0067](req-0067-descriptor-io.md) | [TC-0067](tc-0067-descriptor-io.tex) | `<fcntl.h>`, `<io.h>`, `<unistd.h>`, `<stdio.h>` | Microsoft CRT and POSIX.1-2017 | Shared descriptor input and output |
| [REQ-0068](req-0068-posix-fnmatch.md) | [TC-0068](tc-0068-posix-fnmatch.tex) | `<fnmatch.h>` | POSIX.1-2017 | Selected filename-pattern matching |
| [REQ-0069](req-0069-posix-getopt.md) | [TC-0069](tc-0069-posix-getopt.tex) | `<getopt.h>` | POSIX and GNU compatibility | Selected ordered option parsing |
| [REQ-0070](req-0070-command-streams.md) | [TC-0070](tc-0070-command-streams.tex) | `<stdio.h>` | Microsoft CRT and POSIX.1-2017 | Shell command streams |
| [REQ-0071](req-0071-posix-threads.md) | [TC-0071](tc-0071-posix-threads.tex) | `<pthread.h>` | Selected POSIX.1-2017 | Mutexes, condition variables, and thread lifecycle |
| [REQ-0072](req-0072-file-mapping.md) | [TC-0072](tc-0072-file-mapping.tex) | `<sys/mman.h>` | Selected POSIX.1-2017 | Read-only file mapping |
| [REQ-0073](req-0073-thread-pool.md) | [TC-0073](tc-0073-thread-pool.tex) | `<wcrt/thread_pool.h>` | WCRT extension | Fixed worker pool, drain, and shutdown |
| [REQ-0074](req-0074-thread-safe-streams.md) | [TC-0074](tc-0074-thread-safe-streams.tex) | `<stdio.h>`, `<io.h>`, `<unistd.h>` | WCRT extension | Thread-safe stream allocation and release |

## Processor information extension

| Requirement | Test case | Header | Source | Scope |
| --- | --- | --- | --- | --- |
| [REQ-0075](req-0075-cpu-information.md) | [TC-0075](tc-0075-cpu-information.tex) | `<wcrt/cpu.h>` | WCRT extension | Startup-initialized capabilities and fresh processor counts |

## Additional VC6-era Microsoft compatibility

| Requirement | Test | Header | Profile | Coverage |
| --- | --- | --- | --- | --- |
| [REQ-0076](req-0076-ms-path-components.md) | [TC-0076](tc-0076-ms-path-components.tex) | `<stdlib.h>` | Microsoft compatibility | Narrow path construction, splitting and buffer constants; genuine VC6 qualification Unknown |
| [REQ-0077](req-0077-ms-i64-format.md) | [TC-0077](tc-0077-ms-i64-format.tex) | `<stdio.h>` | Microsoft compatibility | I64 integer output/input; genuine VC6 qualification Unknown |
| [REQ-0078](req-0078-ms-integer64.md) | [TC-0078](tc-0078-ms-integer64.tex) | `<stdlib.h>`, `<limits.h>` | Microsoft compatibility | Narrow 64-bit conversions and limits; genuine VC6 qualification Unknown |
| [REQ-0079](req-0079-vc6-consumer-headers.md) | [TC-0079](tc-0079-vc6-consumer-headers.tex) | Selected C89/MS headers | VC6 C consumer | Header/compiler adaptation and optional DLL consumer; legacy VC6 time/stat ABI excluded |
| [REQ-0080](req-0080-ms-directory-change.md) | [TC-0080](tc-0080-ms-directory-change.tex) | `<direct.h>` | Microsoft compatibility | Narrow directory change/removal and errors |
| [REQ-0081](req-0081-ms-shared-stream.md) | [TC-0081](tc-0081-ms-shared-stream.tex) | `<stdio.h>`, `<share.h>` | Microsoft compatibility | Shared streams and deny-mode constants |
| [REQ-0082](req-0082-ms-descriptor-mode.md) | [TC-0082](tc-0082-ms-descriptor-mode.tex) | `<io.h>` | Microsoft compatibility | Descriptor text/binary mode transitions |
| [REQ-0083](req-0083-ms-shared-descriptor.md) | [TC-0083](tc-0083-ms-shared-descriptor.tex) | `<io.h>` | Microsoft compatibility | Shared descriptor opens and selected creation permissions |
| [REQ-0084](req-0084-ms-drive-query.md) | [TC-0084](tc-0084-ms-drive-query.tex) | `<direct.h>` | Microsoft compatibility | Current drive number and logical-drive mask |
| [REQ-0085](req-0085-ms-drive-directory.md) | [TC-0085](tc-0085-ms-drive-directory.tex) | `<direct.h>` | Microsoft compatibility | Selected drive change and drive-directory queries |
| [REQ-0086](req-0086-ms-stat32-route.md) | [TC-0086](tc-0086-ms-stat32-route.tex) | `<sys/stat.h>` | Explicit stat32 source route | Versioned 32-bit metadata and x86 legacy spelling selector |
| [REQ-0087](req-0087-ms-system-types.md) | [TC-0087](tc-0087-ms-system-types.tex) | `<sys/types.h>`, `<sys/stat.h>` | Microsoft system types | Underscored types and explicit aliases with strict/POSIX isolation |
| [REQ-0088](req-0088-ms-descriptor-size-position.md) | [TC-0088](tc-0088-ms-descriptor-size-position.tex) | `<io.h>` | Microsoft compatibility | Wide positioning and physical regular-file size queries |
| [REQ-0089](req-0089-ms-descriptor-eof.md) | [TC-0089](tc-0089-ms-descriptor-eof.tex) | `<io.h>` | Microsoft compatibility | Physical descriptor position/end equality |
| [REQ-0090](req-0090-ms-native-handle-adoption.md) | [TC-0090](tc-0090-ms-native-handle-adoption.tex) | `<io.h>` | Microsoft compatibility | Pointer-sized native-handle ownership transfer |
| [REQ-0091](req-0091-ms-utime32-route.md) | [TC-0091](tc-0091-ms-utime32-route.tex) | `<sys/utime.h>` | Explicit narrow source route | Legacy timestamp spellings mapped to existing 32-bit interfaces |
| [REQ-0092](req-0092-ms-error-names.md) | [TC-0092](tc-0092-ms-error-names.tex) | `<errno.h>` | Selected Microsoft names | EIO/EFBIG vocabulary without POSIX surface selection |
| [REQ-0104](req-0104-ms-rand-s.md) | [TC-0104](tc-0104-ms-rand-s.tex) | `<stdlib.h>` | Microsoft compatibility | Secure random integers from the Windows system RNG |
| [REQ-0106](req-0106-ms-thread-ex.md) | [TC-0106](tc-0106-ms-thread-ex.tex) | `<process.h>` | Microsoft compatibility | Native thread creation, suspended start, thread ID and exit status |
| [REQ-0107](req-0107-gnu-crt-diagnostics.md) | [TC-0107](tc-0107-gnu-crt-diagnostics.tex) | `<wcrt/gnu_crt.h>` | GNU archive C ABI | WCRT standard streams, bounded formatting and assertion diagnostics |
| [REQ-0109](req-0109-ms-wide-path.md) | [TC-0109](tc-0109-ms-wide-path.tex) | `<stdio.h>`, `<direct.h>` | Microsoft compatibility | UTF-16 stream open, directory creation and working directory |
| [REQ-0111](req-0111-ms-dupenv-s.md) | [TC-0111](tc-0111-ms-dupenv-s.tex) | `<stdlib.h>` | Microsoft compatibility | Owned snapshots of process environment values |
| [REQ-0112](req-0112-ms-localtime-s.md) | [TC-0112](tc-0112-ms-localtime-s.tex) | `<time.h>` | Microsoft compatibility | Caller-owned local calendar conversion at both Windows timestamp widths |
| [REQ-0114](req-0114-ms-wide-string-compat.md) | [TC-0114](tc-0114-ms-wide-string-compat.tex) | `<string.h>`, `<wchar.h>` | Microsoft compatibility | Case-insensitive UTF-16 comparison, bounded length and secure bounded copy |
| [REQ-0115](req-0115-ms-narrow-environment.md) | [TC-0115](tc-0115-ms-narrow-environment.tex) | `<stdlib.h>` | Microsoft compatibility | Narrow environment vector for WFC enumeration |
| [REQ-0118](req-0118-ms-wfc-crt-helpers.md) | [TC-0118](tc-0118-ms-wfc-crt-helpers.tex) | `<stdlib.h>`, `<process.h>`, `<time.h>`, `<string.h>` | Microsoft compatibility | WFC startup and utility imports |
| [REQ-0121](req-0121-ms-wide-path-components.md) | [TC-0121](tc-0121-ms-wide-path-components.tex) | `<stdlib.h>`, `<wchar.h>` | Microsoft compatibility | Bounded UTF-16 path construction and splitting for WFC |
| [REQ-0123](req-0123-ms-module-startup.md) | [TC-0123](tc-0123-ms-module-startup.tex) | `<process.h>` | Microsoft compatibility | Checked initializer ranges and per-module exit callbacks for WFC |
| [REQ-0124](req-0124-ms-math-classification.md) | [TC-0124](tc-0124-ms-math-classification.tex) | `<math.h>` | Microsoft compatibility | Binary32 and binary64 classification and sign helpers for WFC |
| [REQ-0127](req-0127-ms-allocation-size.md) | [TC-0127](tc-0127-ms-allocation-size.tex) | `<stdlib.h>` | Microsoft compatibility | WFC Debug process-heap allocation size queries |
| [REQ-0128](req-0128-ms-new-handler.md) | [TC-0128](tc-0128-ms-new-handler.tex) | `<new.h>` | Microsoft compatibility | WFC allocation-failure callback and retry mode |
| [REQ-0129](req-0129-ms-stream-locks.md) | [TC-0129](tc-0129-ms-stream-locks.tex) | `<stdio.h>` | Microsoft compatibility | Recursive locking for WFC and GNU formatted I/O |
| [REQ-0130](req-0130-ms-process-exit.md) | [TC-0130](tc-0130-ms-process-exit.tex) | `<process.h>`, `<stdlib.h>` | Microsoft compatibility | Normal and quick WFC process exit callbacks |
| [REQ-0131](req-0131-ms-narrow-argv.md) | [TC-0131](tc-0131-ms-narrow-argv.tex) | `<process.h>`, `<stdlib.h>` | Microsoft compatibility | WFC argument configuration and address getters |
| [REQ-0132](req-0132-gcc-wfc-arm64-compiler.md) | [TC-0132](tc-0132-gcc-wfc-arm64-compiler.tex) | WFC lexer, parser, lowering and ARM64 emitter | GCC C++ consumer | Real WFC compiler units linked with an ARM64 WCRT import library |
| [REQ-0136](req-0136-ms-runtime-failure.md) | [TC-0136](tc-0136-ms-runtime-failure.tex) | `<process.h>`, `<stdlib.h>` | Microsoft compatibility | WFC DLL fault disposition and fatal invalid arguments |
| [REQ-0137](req-0137-ms-thread-settings.md) | [TC-0137](tc-0137-ms-thread-settings.tex) | `<locale.h>`, `<stdlib.h>` | Microsoft compatibility | WFC thread locale and invalid parameter handler settings |
| [REQ-0138](req-0138-ms-stdio.md) | [TC-0138](tc-0138-ms-stdio.tex) | `<wcrt/ms_stdio.h>` | Microsoft compatibility | WFC narrow and wide formatted output ABI |
| [REQ-0139](req-0139-ms-termination.md) | [TC-0139](tc-0139-ms-termination.tex) | `<process.h>`, `<wcrt/ms_terminate.h>` | Microsoft compatibility | WFC application type, executable TLS cleanup, and termination |
| [REQ-0140](req-0140-ms-seh-exe.md) | [TC-0140](tc-0140-ms-seh-exe.tex) | `<process.h>` | Microsoft compatibility | WFC executable exception filtering |
| [REQ-0141](req-0141-ms-matherr.md) | [TC-0141](tc-0141-ms-matherr.tex) | `<math.h>` | Microsoft compatibility | WFC math error callback registration |
| [REQ-0142](req-0142-ms-commode.md) | [TC-0142](tc-0142-ms-commode.tex) | `<stdio.h>` | Microsoft compatibility | WFC stream commit mode |
| [REQ-0143](req-0143-ms-stream-buffer.md) | [TC-0143](tc-0143-ms-stream-buffer.tex) | `<stdio.h>` | Microsoft compatibility | WFC C++ file buffer access |
| [REQ-0144](req-0144-ms-debug-report.md) | [TC-0144](tc-0144-ms-debug-report.tex) | `<crtdbg.h>` | Microsoft compatibility | WFC narrow and wide debug reports |
| [REQ-0145](req-0145-ms-debug-heap.md) | [TC-0145](tc-0145-ms-debug-heap.tex) | `<crtdbg.h>` | Microsoft compatibility | WFC debug heap allocation and release |
| [REQ-0146](req-0146-ms-x86-libm.md) | [TC-0146](tc-0146-ms-x86-libm.tex) | `<float.h>` and x86 register entries | Microsoft compatibility | WFC x86 math ABI and floating-point control |
| [REQ-0147](req-0147-ms-x86-math-exception.md) | [TC-0147](tc-0147-ms-x86-math-exception.tex) | x86 math ABI | Microsoft compatibility | WFC x86 unary floating-point exceptions |

## C++ consumer foundation

| Requirement | Test | Header | Profile | Coverage |
| --- | --- | --- | --- | --- |
| [REQ-0133](req-0133-gcc-cpp-dll-consumer.md) | [TC-0133](tc-0133-gcc-cpp-dll-consumer.tex) | `<stddef.h>`, `<stdint.h>` and selected C DLL interfaces | Bounded x64 GCC C++ consumer | C++11/20 integer headers and C89 isolation; C++20 DLL ABI without a host CRT; full C++ runtime excluded |
| [REQ-0134](req-0134-gcc-cpp-wide-consumer.md) | [TC-0134](tc-0134-gcc-cpp-wide-consumer.tex) | `<wchar.h>`, `<wctype.h>`, `<wcrt/cpp_abi.h>` | Bounded x64 GCC C++ wide consumer | Wide headers and C89 isolation; binary64 long-double ABI check; conversions, classification, WEOF, formatting/scanning and wide streams |
| [REQ-0135](req-0135-gcc-cpp-narrow-consumer.md) | [TC-0135](tc-0135-gcc-cpp-narrow-consumer.tex) | Selected C99 narrow headers and C++ `<stddef.h>` | Bounded x64 GCC C++ narrow consumer | C++ C99 declarations, max alignment, binary64 ABI, variadic I/O and conversion calls; isolated string/vector/exception header compilation |
| [REQ-0105](req-0105-gcc-cpp-runtime-probe.md) | [TC-0105](tc-0105-gcc-cpp-runtime-probe.tex) | `<errno.h>`, GNU runtime archives | Bounded x64 GNU C++ runtime | Shared errno accessor, native TLS, static lifecycle, exception unwinding and RTTI |
| [REQ-0108](req-0108-gcc-cpp-thread-probe.md) | [TC-0108](tc-0108-gcc-cpp-thread-probe.tex) | `<setjmp.h>`, source-built Winpthreads | Bounded x64 GNU C++ threads | Native threads, condition variables, TLS isolation and pthread nonlocal exit |
| [REQ-0110](req-0110-gcc-cpp-file-streams.md) | [TC-0110](tc-0110-gcc-cpp-file-streams.tex) | `<fstream>`, `<filesystem>`, `<regex>` | Bounded x64 GNU C++ file streams | Regex, console and binary stream round trip with a supplementary Unicode filename |
| [REQ-0113](req-0113-gcc-wfc-frontend.md) | [TC-0113](tc-0113-gcc-wfc-frontend.tex) | WFC lexer and parser | Bounded x64 GCC WFC consumer | Exact date tokenization and parsing using WCRT calendar and formatting exports |
| [REQ-0116](req-0116-gcc-wfc-cli.md) | [TC-0116](tc-0116-gcc-wfc-cli.tex) | WFC command-line target | x86 and x64 GCC WFC executables | Import audit, startup, BASIC arithmetic, dates, environment and interpreted and native execution |
| [REQ-0117](req-0117-gcc-wfc-runtime-dll.md) | [TC-0117](tc-0117-gcc-wfc-runtime-dll.tex) | WFC runtime DLL target | GCC WFC DLL | Exact runtime exports, module-owned callbacks, explicit unloading and BASIC execution |
| [REQ-0119](req-0119-gcc-wfc-dynamic-package.md) | [TC-0119](tc-0119-gcc-wfc-dynamic-package.tex) | WFC launcher and packager | GCC WFC dynamic executable | Adjacent runtime discovery, preserved imports and native BASIC payload execution |
| [REQ-0120](req-0120-gcc-wfc-components.md) | [TC-0120](tc-0120-gcc-wfc-components.tex) | Shared WFC components | GCC controls, ADODB and VB runtime | PE imports and export ordinals, COM class activation and ADODB type library |
| [REQ-0122](req-0122-gcc-wfc-shared-distribution.md) | [TC-0122](tc-0122-gcc-wfc-shared-distribution.tex) | WFC shared-control distribution | GCC CLI and runtime DLL | Shared import closure and native package bundling |
| [REQ-0125](req-0125-gcc-wfc-math.md) | [TC-0125](tc-0125-gcc-wfc-math.tex) | WFC exponential and power | GCC CLI and runtime DLL | BASIC overflow and numeric precision with WCRT |
| [REQ-0126](req-0126-wfc-win2000-repin.md) | [TC-0126](tc-0126-wfc-win2000-repin.tex) | WFC Windows 2000 runtime | TinyCC x86 static executable | Relink, legacy imports, and native BASIC parity |

## Shared acceptance gates

Every requirement is complete only when its header and implementation files
exist; all named functions, macros, types, objects, and structure members are
tested; TinyCC builds do not silently use a host CRT; tests map back to the
cited draft clauses; Windows 2000 x86 import checks pass where applicable; and
implementation-defined choices and deviations are documented.

Shared runtime requirements—startup, ABI, Windows adaptation, imports, and
test-manifest structure—will receive subsequent requirement numbers rather than
being nested beneath a header requirement.

The rationale for keeping console and GUI startup outside `libwcrt.a` is
recorded in
[ADR-0001](adr-0001-separate-optional-pe-startup-objects.md).
