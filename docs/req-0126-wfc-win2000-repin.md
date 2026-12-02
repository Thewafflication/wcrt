# REQ-0126 WFC legacy runtime relink with the current WCRT

Relink WFC's x86 `wfcw2k.exe` from its C source and the current WCRT static
archive. Its imports shall fit the union of the existing Windows 2000 WFC and
WCRT policies. Record the exact entries that require an update to WFC's
current policy before it can adopt the new WCRT revision.

The legacy runtime shall reproduce the supported native BASIC fixture
results, including output, error output, and exit status. WFC shall refuse
unsupported legacy programs in strict mode and keep its default-target
fallback behavior.
