# C++ consumer test manifest

| Requirement | Specification | Sources/runner | Coverage |
| --- | --- | --- | --- |
| REQ-0093 | [TC-0093](../../docs/tc-0093-gcc-cpp-dll-consumer.tex) | `integer-headers.cpp`, `language-consumer.cpp`, `../../tools/test-gcc-cpp-consumer.py` | C++11/20 headers, C89 isolation; C++20 language/WCRT x64 DLL ABI; automatic destruction, heap, streams, errno, exit callbacks; import gate excludes host runtimes |
| REQ-0094 | [TC-0094](../../docs/tc-0094-gcc-cpp-wide-consumer.tex) | `wide-headers.cpp`, `wide-consumer.cpp`, `../../tools/test-gcc-cpp-consumer.py --profile wide` | C++11/20 wide headers, C89 isolation, negative long-double ABI check; C++20 conversions, classification, WEOF, numbers, variadic I/O and wide streams |

`standard-library-probe.cpp` is a work-plan assessment input. Its current
compile failure is retained as an integration gap; it is not a passing test or
a supported libstdc++ configuration. The broader WFC compatibility matrix
remains open.
