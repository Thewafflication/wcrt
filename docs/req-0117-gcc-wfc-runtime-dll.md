# REQ-0117 GCC WFC runtime DLL with WCRT

Build the actual `wfcrt.dll` runtime from the selected WFC source and its
static component libraries. The DLL shall expose `wfc_entry` and
`wfc_runtime_version` with their existing C ABI and ordinals. Its PE imports
shall use WCRT and the selected Windows providers.

The GNU DLL startup shall run module constructors at attach and keep the DLL's
exit callbacks in module-owned storage. Explicit unload after all users of the
DLL have finished shall execute the callbacks in reverse registration order.
The WFC entry bridge shall initialize the matching stream facets on first use
outside the Windows loader lock. [Windows DLL entry-point contract](https://learn.microsoft.com/en-us/windows/win32/dlls/dllmain)

The test loader shall call the real runtime exports for version reporting and
the REQ-0116 BASIC cases. A separate C++ DLL shall prove construction,
exception handling, two load/unload cycles, and exit callback and destructor
ordering. The loader and fixture shall import only WCRT and kernel32.
