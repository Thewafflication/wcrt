# REQ-0142 Microsoft stream commit mode

WCRT shall expose `__p__commode` as a stable pointer to the process default
file commit setting, initially zero. Stream opens shall capture the `0x0800`
commit flag. The `c` and `n` mode modifiers shall override that default for
individual streams. Changing the default shall affect subsequent opens.

`fflush(stream)` shall request a filesystem commit when the stream is
configured for it. `fflush(NULL)` shall commit writable streams configured
for it. A failed commit shall return `EOF` and set `errno` to `EBADF`.

[Microsoft commit mode](https://learn.microsoft.com/en-us/cpp/c-runtime-library/p-commode)
