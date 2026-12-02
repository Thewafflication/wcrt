# REQ-0136 Microsoft runtime failure entry points

WCRT shall expose _invoke_watson and _seh_filter_dll for WFC startup
objects. _invoke_watson shall terminate the process with the Windows fast
failure status and invalid-argument reason when the platform supports
fast failure. On older Windows it shall terminate with the invalid CRT
parameter status. Both paths bypass normal C exit callbacks.

_seh_filter_dll shall return EXCEPTION_CONTINUE_SEARCH for DLL
startup faults. Native faults remain in Windows exception dispatch.
The MSVC C++ exception code also has no C signal mapping. Neither case
shall invoke a C signal handler.

[Microsoft invalid parameter reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/invalid-parameter-functions),
[Windows fail-fast API reference](https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-raisefailfastexception),
and [Microsoft startup exception filters](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/seh-filter-dll-seh-filter-exe).
