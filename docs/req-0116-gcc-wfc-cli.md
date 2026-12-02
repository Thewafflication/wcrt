# REQ-0116 GCC WFC command-line executable with WCRT

Compile and link the actual x86 and x64 WFC command-line targets, their static control
libraries and SQLite from the selected WFC checkout. Use the GCC C++20
runtime with the verified WCRT C and C++ support from REQ-0108 and REQ-0110.
The WFC process shall use WCRT startup, assembled arguments and normal exit.

The executable's PE imports shall resolve to WCRT and the Windows DLLs
supplied by the build. The executable shall import the WCRT calendar,
formatting, environment and wide file entry points used by the test. The
packaged WCRT DLL shall import only kernel32.

The executable shall report its version, evaluate arithmetic, format a date,
read a process environment value and execute an on-disk BASIC file through
both WFC's interpreter and its native compiler. Run the assessment with
the x86 and x64 Debug and Release WCRT packages and record source, tool and binary
identities, imports, commands and results.
