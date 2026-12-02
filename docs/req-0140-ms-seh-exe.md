# REQ-0140 Microsoft executable exception filter

WCRT shall expose _seh_filter_exe for native WFC executables. The filter
shall map access violations to SIGSEGV, illegal and privileged
instructions to SIGILL, and the documented hardware floating-point
exceptions to SIGFPE. Other exceptions shall continue the Windows
handler search.

The filter shall consult WCRT's C signal dispositions. A default
disposition shall continue the search. An ignored exception or a
returning signal handler shall request continued execution. Installed
handlers shall reset to the default before delivery, and floating-point
handlers may receive the Windows CRT subtype as a second argument.

[Microsoft executable exception filter reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/seh-filter-dll-seh-filter-exe).
