# REQ-0105 — Bounded GCC C++ runtime on x64

WCRT shall export `_errno()` as a C function. Its declaration is available
through `<errno.h>` under `WCRT_MS_ERRNO`. It returns the address of WCRT's
process-wide `wcrt_errno` so compiled GNU libraries and WCRT calls observe the
same state. Concurrent CRT callers still require a thread-local errno migration.

The x64 probe shall link the selected w64devkit archives to WCRT with default
libraries disabled. The register and unwind support comes from libgcc, startup
TLS comes from MinGW, and pthread mutexes come from Winpthreads. The Winpthreads
mutex representation must match the prebuilt GNU archives. WCRT supplies its C
ABI, including allocation, `_errno`, `rand_s`, and normal termination.

TC-0105 shall exercise standard strings and vectors, throwing and catching a
standard exception with stack cleanup, RTTI, native TLS access, initialization
and destruction of a static object, and WCRT's errno and random-number calls.
The probe also exercises C++ `<cmath>` classification and the WCRT DLL's
fused multiply-add functions for double and binary64 long double.
The runner shall check the linker providers, PE TLS directory, and executable
and DLL imports before execution. Evidence shall retain tool and input hashes
and the exact build commands.

Qualification covers a single-threaded executable using an explicit GNU entry
point and these library paths. WFC's full standard-library surface, concurrent
CRT state, DLL C++ lifecycle, and additional architectures remain open.
