# REQ-0124 Microsoft floating-point classification helpers

WCRT shall export `_dclass`, `_fdclass`, `_dtest`, `_fdtest`, and
`_dsign` for the WFC CLI, runtime, and VB runtime import sets. The
classifiers shall return Microsoft's signed 16-bit values for zero,
subnormal, finite normal, infinite, and NaN inputs. The pointer forms
shall leave the caller's bit pattern unchanged. `_dsign` shall return one
for a negative sign bit, including negative zero and NaNs. These interfaces
shall preserve `errno` and the existing C floating-point classifier values.
