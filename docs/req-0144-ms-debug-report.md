# REQ-0144 Microsoft debug reports

WCRT shall provide `_CrtDbgReport` and `_CrtDbgReportW` for WFC debug
builds. The reports shall accept the Microsoft variadic format,
include the optional file and line prefix, and include the assertion
prefix and line ending for assertions. An invalid report type shall
return `-1`.

The mode and output file can be set or queried per report type.
The report shall send output to the selected file, debugger, or Windows
dialog. Warnings default to debugger output. Errors and assertions
default to a dialog with Abort, Retry and Ignore. Redirected wide file
output shall use bytes in the C locale when possible and UTF-16 otherwise.
