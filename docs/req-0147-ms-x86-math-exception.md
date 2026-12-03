# REQ-0147 Microsoft x86 unary floating-point exceptions

The x86 `_except1` import shall accept the Microsoft exception flags,
operation, argument, provisional result and x87 control word. For masked
exceptions it shall produce the adjusted result, preserve the required
sticky flags and dispatch the math error callback when applicable.

For an unmasked exception it shall raise the corresponding continuable
Windows exception with one argument pointing to an x86 IEEE exception
record. A handler that resumes execution may replace the result value.
The function shall restore the supplied x87 controls and apply the
Microsoft math error `errno` policy.

[Microsoft IEEE exception record](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fpieee-flt)
