#define _CRT_SECURE_NO_WARNINGS
#include <algorithm>
#include <cstdio>
#include <fstream>

// Instantiate the installed STL header against the probe's import table.
struct probe_traits : std::char_traits<char> {};
using file_buffer = std::basic_filebuf<char, probe_traits>;

int main()
{
    char name[L_tmpnam] = {};
    if (!std::tmpnam(name)) return 1;
    auto file = std::fopen(name, "w+b");
    if (!file) return 2;

    int status = 0;
    {
        file_buffer buffer(file);
        const char content[] = "WFC filebuf bridge";
        char roundtrip[sizeof(content)] = {};
        constexpr auto length = sizeof(content) - 1;
        if (buffer.sputc('!') != '!' || buffer.sputn(content, length) != length ||
            buffer.pubsync() != 0 ||
            buffer.pubseekoff(0, std::ios_base::beg) == file_buffer::pos_type(-1) ||
            buffer.sgetc() != '!' || buffer.sbumpc() != '!' ||
            buffer.sgetn(roundtrip, length) != length ||
            !std::equal(content, content + length, roundtrip) ||
            buffer.sgetc() != probe_traits::eof()) status = 3;
    }
    if (std::fclose(file) != 0 || std::remove(name) != 0) return 4;
    return status;
}
