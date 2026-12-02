# REQ-0113 GCC-built WFC lexer and parser with WCRT

Compile the lexer and parser from an explicitly supplied WFC source checkout
with GCC 16.2 and the WCRT C headers. Include the matching Winpthreads headers
and archive used by REQ-0108. Record the source units and every included
header. The executable shall import only WCRT and kernel32, and the PE
audit shall verify that WCRT supplies `_localtime64_s` and `snprintf`.

The actual WFC lexer shall tokenize the Visual Basic date `#3/14/2024#` as
OLE Automation serial `45365` without altering the exact decimal integer.
The actual parser shall accept a procedure containing a date literal with no
explicit year. The same process shall finish the selected GNU runtime checks.
Run the gate with the x64 Debug and Release WCRT packages.
