# REQ-0146 Microsoft x86 math calling conventions

`_CIfmod` shall consume the x87 divisor and dividend in `ST(0)` and
`ST(1)` and return the result in `ST(0)`. The nine required
`_libm_sse2_*_precise` imports shall consume arguments in `XMM0`
and, for `pow`, `XMM1`. They shall return the result in `XMM0` and
preserve the caller's x87 control word. Domain and range errors shall
use Microsoft infinities, NaNs and `errno` conventions.

The x86 `_controlfp_s` entry point shall read and update supported x87
and SSE controls. It shall keep the denormal operand exception mask,
signal disagreements in shared controls, and validate requested flags
through the invalid parameter handler. Passing a null result pointer
shall still apply a valid setting.

[Microsoft control word reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/controlfp-s)
