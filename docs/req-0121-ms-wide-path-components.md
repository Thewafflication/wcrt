# REQ-0121 Microsoft bounded UTF-16 path components

WCRT shall export the Microsoft `_wmakepath_s` and `_wsplitpath_s` interfaces
imported by the controlled WFC Debug distribution. Capacities count UTF-16
code units, including the terminator. Construction inserts the drive
separator, missing directory separator and missing extension period.
Splitting uses the initial drive, the last directory separator and the last
period in the filename. Both slash styles shall be preserved. The functions
operate on strings and accept optional components.
[Microsoft path construction reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/makepath-s-wmakepath-s)
and [Microsoft path splitting reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/splitpath-s-wsplitpath-s).

An invalid argument shall return `EINVAL` and set `errno`. Insufficient
capacity shall return `ERANGE`, set `errno`, and empty the writable outputs.
WCRT respects the supplied capacity when clearing outputs, including a zero
capacity on an invalid split argument. Successful operations preserve
`errno`. Provide the array-size overloads in C++.
