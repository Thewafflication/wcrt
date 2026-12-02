# REQ-0137 Microsoft thread locale and parameter handlers

WCRT shall expose _configthreadlocale for WFC startup. Query, enable and
disable shall return the calling thread's previous mode. A new thread
shall start with the process locale selected. The private locale and the
process locale both use WCRT's C locale. The internal startup selector
minus one shall return the current mode.

An invalid mode shall set EINVAL and dispatch to the Microsoft invalid
parameter handler. WCRT shall support a thread-specific handler and a
process-wide handler. Dispatch shall prefer the thread-specific handler,
fall back to the process-wide handler, and use _invoke_watson when no
handler is registered. Handler setters shall return the previous
registration. The no-info variants shall pass null diagnostics and the
non-returning variant shall terminate even if the handler returns.

WCRT DLL unload shall release TLS slots acquired for these settings.

[Microsoft locale mode reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/configthreadlocale)
and [Microsoft parameter handler reference](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/set-invalid-parameter-handler-set-thread-local-invalid-parameter-handler).
