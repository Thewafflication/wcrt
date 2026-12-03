/**
 * @file ms-debug-heap.c
 * @brief Exercises the Microsoft debug heap.
 */

#include <crtdbg.h>
#include <errno.h>
#include <io.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    unsigned char *block;
    unsigned char *grown;
    unsigned char *clear;
    FILE *stream;
    _HFILE handle;
    char messages[512];
    size_t read;
    size_t index;
    const int client = _CLIENT_BLOCK | (7 << 16);

    block = _malloc_dbg(29, client, __FILE__, __LINE__);
    clear = _calloc_dbg(7, 5, _NORMAL_BLOCK, __FILE__, __LINE__);
    if (!block || !clear || _msize(block) != 29 || _msize(clear) != 35 ||
        (uintptr_t)block % (sizeof(void *) * 2) != 0) return 1;
    for (index = 0; index < 29; ++index) if (block[index] != 0xcd) return 2;
    for (index = 0; index < 35; ++index) if (clear[index] != 0) return 3;
    memset(block, 0x73, 29);
    grown = realloc(block, 67);
    if (!grown || _msize(grown) != 67) return 4;
    for (index = 0; index < 29; ++index) if (grown[index] != 0x73) return 5;
    for (index = 29; index < 67; ++index) if (grown[index] != 0xcd) return 6;
    free(grown);
    _free_dbg(clear, _UNKNOWN_BLOCK);
    block = malloc(15);
    if (!block) return 7;
    _free_dbg(block, _NORMAL_BLOCK);
    _free_dbg(NULL, _UNKNOWN_BLOCK);

    block = _malloc_dbg(0, _CRT_BLOCK, NULL, 0);
    if (!block || _msize(block) != 0) return 8;
    _free_dbg(block, _NORMAL_BLOCK);
    errno = 0;
    if (_calloc_dbg((size_t)-1, 3, _NORMAL_BLOCK, NULL, 0) != NULL ||
        errno != ENOMEM)
        return 9;
    errno = 0;
    if (_malloc_dbg((size_t)-1, _NORMAL_BLOCK, NULL, 0) != NULL ||
        errno != ENOMEM)
        return 10;

    stream = tmpfile();
    if (!stream) return 11;
    handle = (_HFILE)_get_osfhandle(_fileno(stream));
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, handle);
    _CrtSetReportFile(_CRT_ASSERT, handle);
    block = _malloc_dbg(8, client, "guard.c", 37);
    if (!block) return 12;
    /* Both writes target the reserved guard storage of this test block. */
    block[-1] = 0x17;
    block[8] = 0x21;
    _free_dbg(block, _NORMAL_BLOCK);
    if (fseek(stream, 0, SEEK_SET) != 0) return 13;
    read = fread(messages, 1, sizeof(messages) - 1, stream);
    messages[read] = '\0';
    if (!strstr(
            messages, "guard.c(37) : HEAP CORRUPTION DETECTED: before block") ||
        !strstr(
            messages, "guard.c(37) : HEAP CORRUPTION DETECTED: after block") ||
        !strstr(messages, "Assertion failed: Incorrect debug heap block type"))
        return 14;
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_INVALID_HFILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_INVALID_HFILE);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_WNDW);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_WNDW);
    return fclose(stream) != 0 ? 15 : 0;
}
