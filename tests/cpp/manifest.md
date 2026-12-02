# C++ consumer test manifest

| Requirement | Specification | Sources/runner | Coverage |
| --- | --- | --- | --- |
| REQ-0133 | [TC-0133](../../docs/tc-0133-gcc-cpp-dll-consumer.tex) | `integer-headers.cpp`, `language-consumer.cpp`, `../../tools/test-gcc-cpp-consumer.py` | C++11/20 headers, C89 isolation; C++20 language/WCRT x64 DLL ABI; automatic destruction, heap, streams, errno, exit callbacks; import gate excludes host runtimes |
| REQ-0134 | [TC-0134](../../docs/tc-0134-gcc-cpp-wide-consumer.tex) | `wide-headers.cpp`, `wide-consumer.cpp`, `../../tools/test-gcc-cpp-consumer.py --profile wide` | C++11/20 wide headers, C89 isolation, negative long-double ABI check; C++20 conversions, classification, WEOF, numbers, variadic I/O and wide streams |
| REQ-0135 | [TC-0135](../../docs/tc-0135-gcc-cpp-narrow-consumer.tex) | `narrow-headers.cpp`, `narrow-consumer.cpp`, `../../tools/test-gcc-cpp-consumer.py --profile narrow` | C++11/20 narrow C99 selection, max alignment, ABI negative controls; conversions, overflow errno, variadic copies, bounded I/O, scanning and allocation |
| REQ-0105 | [TC-0105](../../docs/tc-0105-gcc-cpp-runtime-probe.tex) | `standard-library-runtime.cpp`, `../../tools/test-gcc-stdlib-headers.py --wcrt-build` | x64 GNU startup, native TLS, exception unwinding, RTTI, C library calls and static destruction |
| REQ-0108 | [TC-0108](../../docs/tc-0108-gcc-cpp-thread-probe.tex) | `standard-library-runtime.cpp`, `../../tools/test-gcc-stdlib-headers.py --winpthreads-source` | x64 GNU threads with source-built Winpthreads, mutex and condition variable, TLS, join and pthread exit |
| REQ-0110 | [TC-0110](../../docs/tc-0110-gcc-cpp-file-streams.tex) | `standard-library-runtime.cpp`, `../../tools/test-gcc-stdlib-headers.py --libstdcxx-source` | x64 GNU C++ regex, console and binary file streams with a supplementary Unicode path |
| REQ-0113 | [TC-0113](../../docs/tc-0113-gcc-wfc-frontend.tex) | `standard-library-runtime.cpp`, `../../tools/test-gcc-stdlib-headers.py --wfc-source` | Actual WFC lexer and parser use the calendar and exact decimal formatter in WCRT |
| REQ-0116 | [TC-0116](../../docs/tc-0116-gcc-wfc-cli.tex) | `../../tools/test-gcc-wfc-cli.py` | x86 and x64 WFC CLI and static dependencies, WCRT import audit, startup, interpreter and native runtime |
| REQ-0117 | [TC-0117](../../docs/tc-0117-gcc-wfc-runtime-dll.tex) | `../../tools/test-gcc-wfc-cli.py --runtime-dll` | WFC DLL exports, module-local cleanup, repeated loading and runtime execution |
| REQ-0119 | [TC-0119](../../docs/tc-0119-gcc-wfc-dynamic-package.tex) | `../../tools/test-gcc-wfc-cli.py --runtime-dll --package-with` | Actual WFC launcher, dynamic packaging, import identity and native BASIC execution |
| REQ-0120 | [TC-0120](../../docs/tc-0120-gcc-wfc-components.tex) | `../../tools/test-gcc-wfc-components.py` | Four shared controls, ADODB and VB runtime exports, class activation, and type library |
| REQ-0122 | [TC-0122](../../docs/tc-0122-gcc-wfc-shared-distribution.tex) | `../../tools/test-gcc-wfc-cli.py --control-directory` | Shared controls in the CLI, runtime DLL, and native dynamic package |
| REQ-0125 | [TC-0125](../../docs/tc-0125-gcc-wfc-math.tex) | `../../tools/test-gcc-wfc-cli.py` | WFC exponential and power overflow in the interpreter and native compiler |
| REQ-0126 | [TC-0126](../../docs/tc-0126-wfc-win2000-repin.tex) | `../../tools/test-wfc-win2000-repin.ps1` | Native legacy fixtures and the Windows 2000 import policy delta |
| REQ-0132 | [TC-0132](../../docs/tc-0132-gcc-wfc-arm64-compiler.tex) | `wfc-arm64-compiler.cpp`, `../../tools/test-gcc-wfc-arm64-compiler.py` | Real WFC BASIC-to-ARM64 compiler path with static GNU libraries and WCRT |

`standard-library-probe.cpp` compiles through
`../../tools/test-gcc-stdlib-headers.py`, using explicitly ordered C++ wrapper,
WCRT and compiler header roots. Its `HeaderCompilePass` result does not qualify
libstdc++ linking or execution; the object's unresolved runtime references are
retained as a backlog. The broader WFC compatibility matrix remains open.
