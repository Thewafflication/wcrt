/**
 * @file ms-debug-report.c
 * @brief Checks narrow and wide debug reports.
 */

#include <crtdbg.h>
#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const char expected[] =
        "report.c(12) : test narrow 5\n"
        "report-w.c(27) : test wide 7\n"
        "Assertion failed: count 2\r\n"
        "Assertion failed!\r\n"
        "c\0h\0a\0n\0d\0r\0\x01\x01"
        "_CrtDbgReport: String too long or IO Error";
    static const int default_modes[] = {
        _CRTDBG_MODE_DEBUG, _CRTDBG_MODE_WNDW, _CRTDBG_MODE_WNDW
    };
    FILE *stream = tmpfile();
    _HFILE target;
    int type;
    char observed[sizeof(expected)];
    char oversized[4097];
    if (stream == NULL) return 1;
    target = (_HFILE)_get_osfhandle(_fileno(stream));
    if (target == _CRTDBG_INVALID_HFILE) return 2;
    for (type = _CRT_WARN; type < _CRT_ERRCNT; ++type) {
        if (_CrtSetReportMode(type, _CRTDBG_MODE_FILE) != default_modes[type] ||
            _CrtSetReportMode(type, _CRTDBG_REPORT_MODE) != _CRTDBG_MODE_FILE ||
            _CrtSetReportFile(type, target) != _CRTDBG_INVALID_HFILE ||
            _CrtSetReportFile(type, _CRTDBG_REPORT_FILE) != target) return 3;
    }
    if (_CrtDbgReport(
            _CRT_WARN, "report.c", 12, NULL, "test %s %d\n", "narrow", 5) ||
        _CrtDbgReportW(
            _CRT_ERROR, L"report-w.c", 27, NULL, L"test %s %d\n", L"wide", 7) ||
        _CrtDbgReport(_CRT_ASSERT, NULL, 0, NULL, "count %d", 2) ||
        _CrtDbgReportW(_CRT_ASSERT, NULL, 0, NULL, NULL) ||
        _CrtDbgReportW(_CRT_WARN, NULL, 0, NULL, L"chandr\x0101"))
        return 4;
    memset(oversized, 'z', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';
    if (_CrtDbgReport(_CRT_WARN, NULL, 0, NULL, "%s", oversized)) return 5;
    errno = EINVAL;
    if (_CrtDbgReport(-1, NULL, 0, NULL, NULL) != -1 ||
        _CrtDbgReportW(_CRT_ERRCNT, NULL, 0, NULL, NULL) != -1 ||
        errno != EINVAL)
        return 6;
    if (fseek(stream, 0, SEEK_SET) != 0 ||
        fread(observed, 1, sizeof(observed), stream) != sizeof(expected) - 1 ||
        memcmp(observed, expected, sizeof(expected) - 1)) return 7;
    for (type = _CRT_WARN; type < _CRT_ERRCNT; ++type) {
        if (_CrtSetReportMode(type, default_modes[type]) != _CRTDBG_MODE_FILE ||
            _CrtSetReportFile(type, _CRTDBG_INVALID_HFILE) != target) return 8;
    }
    return fclose(stream) != 0 ? 9 : 0;
}
