/** @file debug_report.c @brief Implements Windows debug CRT reports. */
#include <crtdbg.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wcrt/ms_stdio.h>

#include "../../internal/lock.h"
#include "../../internal/ms_stdio.h"

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

#define WCRT_REPORT_CAPACITY 4096
#define WCRT_REPORT_BODY_LIMIT (WCRT_REPORT_CAPACITY - 24)
#define WCRT_REPORT_TOO_LONG "_CrtDbgReport: String too long or IO Error"
#define WCRT_REPORT_TOO_LONG_W L"_CrtDbgReport: String too long or IO Error"
#define WCRT_REPORT_MODES                                                      \
    (_CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG | _CRTDBG_MODE_WNDW)

__declspec(dllimport) void *WCRT_WINAPI GetStdHandle(unsigned long selector);
__declspec(dllimport) void *WCRT_WINAPI GetModuleHandleA(const char *name);
__declspec(dllimport) void *WCRT_WINAPI GetProcAddress(
    void *module, const char *name);
__declspec(dllimport) void *WCRT_WINAPI LoadLibraryW(const wchar_t *name);
__declspec(dllimport) int WCRT_WINAPI FreeLibrary(void *module);
__declspec(dllimport) int WCRT_WINAPI GetConsoleMode(
    void *handle, unsigned long *mode);
__declspec(dllimport) int WCRT_WINAPI WriteFile(void *handle,
    const void *buffer, unsigned long count, unsigned long *written,
    void *overlapped);

struct wcrt_report_target {
    int mode;
    _HFILE file;
};

static struct wcrt_lock wcrt_report_lock;
static struct wcrt_report_target wcrt_reports[_CRT_ERRCNT] = {
    {_CRTDBG_MODE_DEBUG, _CRTDBG_INVALID_HFILE},
    {_CRTDBG_MODE_WNDW, _CRTDBG_INVALID_HFILE},
    {_CRTDBG_MODE_WNDW, _CRTDBG_INVALID_HFILE}
};

static int wcrt_report_type_valid(int type)
{
    return type >= _CRT_WARN && type < _CRT_ERRCNT;
}

static void wcrt_report_parameter_error(void)
{
    errno = EINVAL;
    _invalid_parameter_noinfo();
}

int __cdecl _CrtSetReportMode(int type, int mode)
{
    int previous;
    if (!wcrt_report_type_valid(type) ||
        (mode != _CRTDBG_REPORT_MODE && (mode & ~WCRT_REPORT_MODES))) {
        wcrt_report_parameter_error();
        return -1;
    }
    if (__wcrt_lock_acquire(&wcrt_report_lock) != 0) return -1;
    previous = wcrt_reports[type].mode;
    if (mode != _CRTDBG_REPORT_MODE) wcrt_reports[type].mode = mode;
    __wcrt_lock_release(&wcrt_report_lock);
    return previous;
}

_HFILE __cdecl _CrtSetReportFile(int type, _HFILE file)
{
    _HFILE previous;
    if (!wcrt_report_type_valid(type)) {
        wcrt_report_parameter_error();
        return _CRTDBG_HFILE_ERROR;
    }
    if (file == _CRTDBG_FILE_STDOUT) file = GetStdHandle((unsigned long)-11);
    else if (file == _CRTDBG_FILE_STDERR)
        file = GetStdHandle((unsigned long)-12);
    if (__wcrt_lock_acquire(&wcrt_report_lock) != 0) return _CRTDBG_HFILE_ERROR;
    previous = wcrt_reports[type].file;
    if (file != _CRTDBG_REPORT_FILE) wcrt_reports[type].file = file;
    __wcrt_lock_release(&wcrt_report_lock);
    return previous;
}

static struct wcrt_report_target wcrt_report_target(int type)
{
    struct wcrt_report_target target = {0, _CRTDBG_INVALID_HFILE};
    if (__wcrt_lock_acquire(&wcrt_report_lock) == 0) {
        target = wcrt_reports[type];
        __wcrt_lock_release(&wcrt_report_lock);
    }
    return target;
}

static void *wcrt_report_kernel_proc(const char *name)
{
    void *kernel = GetModuleHandleA("kernel32.dll");
    return kernel ? GetProcAddress(kernel, name) : NULL;
}

static void wcrt_report_debugger(const void *message, int wide)
{
    typedef void (WCRT_WINAPI *debug_string)(const void *);
    debug_string send = (debug_string)wcrt_report_kernel_proc(
        wide ? "OutputDebugStringW" : "OutputDebugStringA");
    if (send) send(message);
}

static int wcrt_report_window(const void *message, const void *module, int wide)
{
    typedef int(WCRT_WINAPI * message_box)(
        void *, const void *, const void *, unsigned int);
    static const char title[] = "WCRT Debug Runtime";
    static const wchar_t title_w[] = L"WCRT Debug Runtime";
    const void *caption =
        module ? module : (wide ? (const void *)title_w : title);
    void *user = LoadLibraryW(L"user32.dll");
    int result = 0;
    if (user) {
        message_box show = (message_box)GetProcAddress(
            user, wide ? "MessageBoxW" : "MessageBoxA");
        /* Abort/Retry/Ignore, error icon, task modal, foreground. */
        if (show) result = show(NULL, message, caption, 0x12012U);
        FreeLibrary(user);
    }
    if (result == 3) abort();
    return result == 4 ? 1 : result == 5 ? 0 : -1;
}

static void wcrt_report_write(
    _HFILE file, const void *message, unsigned long size)
{
    unsigned long written;
    WriteFile(file, message, size, &written, NULL);
}

static void wcrt_report_write_wide(_HFILE file, const wchar_t *message)
{
    typedef int(WCRT_WINAPI * write_console)(
        void *, const wchar_t *, unsigned long, unsigned long *, void *);
    unsigned long mode;
    size_t length = wcslen(message);
    char bytes[WCRT_REPORT_CAPACITY];
    size_t i;
    if (GetConsoleMode(file, &mode)) {
        write_console write =
            (write_console)wcrt_report_kernel_proc("WriteConsoleW");
        unsigned long written;
        if (write &&
            write(file, message, (unsigned long)length, &written, NULL))
            return;
    }
    for (i = 0; i < length; ++i) {
        if (message[i] > 255) {
            wcrt_report_write(
                file, message, (unsigned long)(length * sizeof(*message)));
            return;
        }
        bytes[i] = (char)message[i];
    }
    wcrt_report_write(file, bytes, (unsigned long)length);
}

int __cdecl _CrtDbgReport(int type, const char *file, int line,
    const char *module, const char *format, ...)
{
    struct wcrt_report_target target;
    char body[WCRT_REPORT_CAPACITY];
    char message[WCRT_REPORT_CAPACITY];
    const char *prefix = "";
    const char *end = "";
    int length = 0;
    va_list arguments;
    if (!wcrt_report_type_valid(type)) return -1;
    target = wcrt_report_target(type);
    body[0] = '\0';
    if (format) {
        va_start(arguments, format);
        length = __stdio_common_vsprintf(WCRT_PRINTF_STANDARD_COUNT, body,
            WCRT_REPORT_BODY_LIMIT, format, NULL, arguments);
        va_end(arguments);
        if (length < 0 || length >= WCRT_REPORT_BODY_LIMIT)
            strcpy(body, WCRT_REPORT_TOO_LONG);
    }
    if (type == _CRT_ASSERT) {
        prefix = format ? "Assertion failed: " : "Assertion failed!";
        end = target.mode & _CRTDBG_MODE_FILE ? "\r\n" : "\n";
    }
    if (file)
        length = _snprintf(message, sizeof(message), "%s(%d) : %s%s%s", file,
            line, prefix, body, end);
    else
        length =
            _snprintf(message, sizeof(message), "%s%s%s", prefix, body, end);
    if (length < 0 || length >= (int)sizeof(message))
        strcpy(message, WCRT_REPORT_TOO_LONG);
    if ((target.mode & _CRTDBG_MODE_FILE) &&
        target.file != _CRTDBG_INVALID_HFILE)
        wcrt_report_write(target.file, message, (unsigned long)strlen(message));
    if (target.mode & _CRTDBG_MODE_DEBUG) wcrt_report_debugger(message, 0);
    return target.mode & _CRTDBG_MODE_WNDW
               ? wcrt_report_window(message, module, 0)
               : 0;
}

int __cdecl _CrtDbgReportW(int type, const wchar_t *file, int line,
    const wchar_t *module, const wchar_t *format, ...)
{
    struct wcrt_report_target target;
    wchar_t body[WCRT_REPORT_CAPACITY];
    wchar_t message[WCRT_REPORT_CAPACITY];
    const wchar_t *prefix = L"";
    const wchar_t *end = L"";
    int length = 0;
    va_list arguments;
    if (!wcrt_report_type_valid(type)) return -1;
    target = wcrt_report_target(type);
    body[0] = L'\0';
    if (format) {
        va_start(arguments, format);
        length = __stdio_common_vswprintf(WCRT_PRINTF_LEGACY_WIDE, body,
            WCRT_REPORT_BODY_LIMIT, format, NULL, arguments);
        va_end(arguments);
        if (length < 0) wcscpy(body, WCRT_REPORT_TOO_LONG_W);
    }
    if (type == _CRT_ASSERT) {
        prefix = format ? L"Assertion failed: " : L"Assertion failed!";
        end = target.mode & _CRTDBG_MODE_FILE ? L"\r\n" : L"\n";
    }
    if (file)
        length = swprintf(message, WCRT_REPORT_CAPACITY, L"%ls(%d) : %ls%ls%ls",
            file, line, prefix, body, end);
    else
        length = swprintf(
            message, WCRT_REPORT_CAPACITY, L"%ls%ls%ls", prefix, body, end);
    if (length < 0) wcscpy(message, WCRT_REPORT_TOO_LONG_W);
    if ((target.mode & _CRTDBG_MODE_FILE) &&
        target.file != _CRTDBG_INVALID_HFILE)
        wcrt_report_write_wide(target.file, message);
    if (target.mode & _CRTDBG_MODE_DEBUG) wcrt_report_debugger(message, 1);
    return target.mode & _CRTDBG_MODE_WNDW
               ? wcrt_report_window(message, module, 1)
               : 0;
}
