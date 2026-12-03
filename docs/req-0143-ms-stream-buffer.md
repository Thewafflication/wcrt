# REQ-0143 Microsoft stream buffer access

WCRT shall expose `_get_stream_buffer_pointers` for MSVC `basic_filebuf`.
The function shall return stable addresses of each stream's buffer base,
position and available-byte fields, with each output independently
optional. It shall report `EINVAL` through the invalid parameter handler
and return `EINVAL` when the stream pointer is null.

The direct I/O stream backend shall expose an empty buffer. A caller such
as `basic_filebuf` shall be able to use ordinary stdio operations when the
available-byte count is zero. Reopening or reusing a stream slot shall
reset the buffer fields.
