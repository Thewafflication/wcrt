# REQ-0119 GCC WFC launcher and dynamic package with WCRT

Build the actual `wfcl.exe` launcher for both verified GNU architectures with
WCRT startup and the compiler support used by the WFC runtime DLL. The
launcher shall find and load the adjacent `wfcrt.dll` and report the version
and result of a BASIC expression through the runtime's public exports.

The WCRT-backed WFC CLI shall package a BASIC source program in native dynamic
mode. The generated executable shall retain the launcher's PE import table,
load the adjacent runtime, and print the expected result. Audit the CLI,
launcher and packaged executable for the expected Windows and WCRT providers.
