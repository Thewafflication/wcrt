# REQ-0123 Microsoft initializer and module exit tables

WCRT shall export the initializer traversal and module exit table functions
imported by WFC's controlled MSVC distribution. `_initterm` and
`_initterm_e` traverse a half-open range, skipping null entries.
`_initterm_e` returns the first nonzero initializer result and stops at
that entry.

`_initialize_onexit_table`, `_register_onexit_function`, and
`_execute_onexit_table` operate on a zero-initialized caller-owned table
with the Microsoft pointer layout. Execution runs callbacks in reverse
registration order, skips null callbacks, includes callbacks registered
during execution, and clears the table. Concurrent registrations on a
shared table retain every callback. A null table returns a negative result.

[Microsoft initializer reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/initterm-initterm-e)
and [Microsoft exit table reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/execute-onexit-table-initialize-onexit-table-register-onexit-function).
