# REQ-0110 GNU C++ file streams with WCRT

The bounded x64 GCC 16.2 C++20 consumer shall open, write, seek, read, size and remove
a file whose UTF-8 name contains a supplementary character. It shall also
exercise regular expressions, string formatting and console output. The same
process shall pass the exception, TLS, thread and shutdown checks of REQ-0105
and REQ-0108.

The file-stream and conversion-facet units come from the matching GCC
libstdc++ source and use WCRT headers. The consumer and rebuilt units use the
same names for types that depend on WCRT's `mbstate_t` layout. The consumer
installs narrow and wide facets for that layout before opening a file.
Stream position queries and seeks that accept `std::fpos` shall use explicit
GNU template instantiations built with the same conversion state. The file
probe checks both input and output position round trips.

The consumer shall import only WCRT and kernel32. The PE audit shall verify
that wide file open, 64-bit stream positioning and bounded string lengths
resolve through WCRT. Run TC-0110 against both packaged Debug and Release DLLs.
