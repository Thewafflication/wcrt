# REQ-0139 Microsoft startup and termination entry points

WCRT shall expose the WFC imports _register_thread_local_exe_atexit_callback,
_set_app_type and terminate. The application type shall be shared across
threads and available through _query_app_type. WCRT's optional Windows
entry points shall record the console or GUI type before calling the
application.

Normal cleanup shall dispatch the registered executable TLS callback with
DLL_PROCESS_DETACH before running the process exit callbacks. Minimal and
quick cleanup leave the executable TLS callback alone. Registering again
after installing a non-null callback shall invoke terminate.

The Microsoft termination handler shall be local to the current thread.
terminate shall call the handler and use the Windows fatal application
exit reason if the handler returns or is absent. On older Windows the
fallback process exit status shall be 3.

[Microsoft termination behavior](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/terminate-crt)
and [Microsoft handler registration](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/set-terminate-crt).
