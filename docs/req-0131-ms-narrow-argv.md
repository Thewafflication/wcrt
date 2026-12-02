# REQ-0131 Microsoft narrow process arguments

WCRT shall expose _configure_narrow_argv and the address getters
__p___argc and __p___argv. The argument count and vector shall come from
the current process command line. The vector shall end with a null pointer.
WCRT console startup shall configure the unexpanded mode and pass these
same values to main.

The unexpanded mode shall parse Windows whitespace, quotes and backslashes,
including the separate rule for the executable name. The expanded mode
shall additionally substitute the matching entries for Windows wildcard
patterns while preserving the directory prefix. An unmatched wildcard
shall remain literal. Matching directory entries shall exclude the dot
and dot-dot aliases.

The no-arguments mode shall leave the configured values intact. Invalid
modes shall report EINVAL without changing them. Previously published
vectors remain valid for the life of the process.

[Microsoft argument parsing rules](https://learn.microsoft.com/en-us/cpp/c-language/parsing-c-command-line-arguments)
and [Microsoft wildcard behavior](https://learn.microsoft.com/en-us/cpp/c-language/expanding-wildcard-arguments).
