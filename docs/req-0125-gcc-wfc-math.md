# REQ-0125 GNU WFC exponential and power behavior

WFC's GNU CLI and runtime DLL shall use WCRT's C++ exponential and power
entry points. Overflow shall produce an infinity that WFC maps to BASIC
error 6. The ordinary C entry points keep their existing finite range
sentinel and error reporting.

Square root shall round the binary64 result under the active rounding
direction. Small integer and half-integer powers shall use the normalized
base and exponent so they retain the precision needed by WFC's numeric
output.
