/** @file crtdbg.h @brief Declares the Microsoft debug reporting surface. */
#ifndef WCRT_CRTDBG_H
#define WCRT_CRTDBG_H

#include <stddef.h>
#include <stdint.h>

#define _CRT_WARN 0
#define _CRT_ERROR 1
#define _CRT_ASSERT 2
#define _CRT_ERRCNT 3

#define _CRTDBG_MODE_FILE 1
#define _CRTDBG_MODE_DEBUG 2
#define _CRTDBG_MODE_WNDW 4
#define _CRTDBG_REPORT_MODE (-1)

typedef void *_HFILE;
#define _CRTDBG_INVALID_HFILE ((_HFILE)(intptr_t)-1)
#define _CRTDBG_HFILE_ERROR ((_HFILE)(intptr_t)-2)
#define _CRTDBG_FILE_STDOUT ((_HFILE)(intptr_t)-4)
#define _CRTDBG_FILE_STDERR ((_HFILE)(intptr_t)-5)
#define _CRTDBG_REPORT_FILE ((_HFILE)(intptr_t)-6)

#define _UNKNOWN_BLOCK (-1)
#define _FREE_BLOCK 0
#define _NORMAL_BLOCK 1
#define _CRT_BLOCK 2
#define _IGNORE_BLOCK 3
#define _CLIENT_BLOCK 4
#define _MAX_BLOCKS 5
#define _BLOCK_TYPE(use) ((use) & 0xffff)
#define _BLOCK_SUBTYPE(use) ((unsigned int)(use) >> 16)

#ifdef __cplusplus
extern "C" {
#endif

int __cdecl _CrtDbgReport(int type, const char *file, int line,
    const char *module, const char *format, ...);
int __cdecl _CrtDbgReportW(int type, const wchar_t *file, int line,
    const wchar_t *module, const wchar_t *format, ...);
int __cdecl _CrtSetReportMode(int type, int mode);
_HFILE __cdecl _CrtSetReportFile(int type, _HFILE file);
void *__cdecl _malloc_dbg(size_t size, int use, const char *file, int line);
void *__cdecl _calloc_dbg(
    size_t count, size_t size, int use, const char *file, int line);
void __cdecl _free_dbg(void *memory, int use);

#ifdef __cplusplus
}
#endif

#endif
