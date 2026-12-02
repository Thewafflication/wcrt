# REQ-0120 GCC WFC shared components with WCRT

Build the four WFC shared controls, ADODB DLL, and VB runtime DLL with GCC
for x86 and x64. The binaries shall link to WCRT, the selected GNU support
archives, and the Windows libraries they use. Their direct PE imports shall
identify WCRT as the C runtime provider.

Preserve the named COM exports and their ordinals from the controlled WFC
build. Preserve the names and explicit ordinals in the WFC VB runtime export
definition. Keep exit callbacks with the shared module that owns them.

Load and unload each shared module from a WCRT-backed process. Check class
factory activation for each control and ADODB without registration. Check
that ADODB exposes the architecture-specific type library from the WFC IDL,
and that the VB runtime's BSTR reversal routine works by name and ordinal.
