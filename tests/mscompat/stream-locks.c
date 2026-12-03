/** @file stream-locks.c @brief Verifies recursive, per-stream stdio locks. */

#include <process.h>
#include <stdio.h>
#include <wchar.h>

#if defined(__TINYC__) || defined(__GNUC__)
#define TEST_WINAPI __attribute__((stdcall))
#else
#define TEST_WINAPI __stdcall
#endif

__declspec(dllimport) void *TEST_WINAPI CreateEventA(
    void *, int, int, const char *);
__declspec(dllimport) int TEST_WINAPI SetEvent(void *);
__declspec(dllimport) unsigned long TEST_WINAPI WaitForSingleObject(
    void *, unsigned long);
__declspec(dllimport) int TEST_WINAPI GetExitCodeThread(
    void *, unsigned long *);
__declspec(dllimport) int TEST_WINAPI CloseHandle(void *);

struct test_streams {
    FILE *locked;
    FILE *independent;
    void *ready;
    int wide;
};

static unsigned int TEST_WINAPI write_from_thread(void *argument)
{
    struct test_streams *streams = argument;
    if (fputc('I', streams->independent) != 'I' || !SetEvent(streams->ready))
        return 1;
    if (streams->wide)
        return fwprintf(streams->locked, L"%lc", L'B') == 1 ? 0 : 2;
    return fprintf(streams->locked, "%c", 'B') == 1 ? 0 : 3;
}

static int check_stream(int wide)
{
    struct test_streams streams;
    void *worker;
    unsigned long status;
    int failed;

    streams.locked = tmpfile();
    streams.independent = tmpfile();
    streams.ready = CreateEventA(NULL, 0, 0, NULL);
    streams.wide = wide;
    if (!streams.locked || !streams.independent || !streams.ready) return 1;

    _lock_file(streams.locked);
    _lock_file(streams.locked);
    worker =
        (void *)_beginthreadex(NULL, 0, write_from_thread, &streams, 0, NULL);
    if (!worker) return 2;
    /* Before blocking on the locked stream, the worker writes to another one.
     */
    failed = WaitForSingleObject(streams.ready, 5000) != 0 ||
        WaitForSingleObject(worker, 50) != 258UL;
    _unlock_file(streams.locked);
    if (WaitForSingleObject(worker, 50) != 258UL) failed = 1;
    if (wide ? fputwc(L'A', streams.locked) != L'A' :
        fwrite("A", 1, 1, streams.locked) != 1) failed = 1;
    _unlock_file(streams.locked);
    if (WaitForSingleObject(worker, 5000) != 0 ||
        !GetExitCodeThread(worker, &status) || status != 0) return 3;
    if (!CloseHandle(worker) || !CloseHandle(streams.ready) || failed) return 4;

    rewind(streams.independent);
    if (fgetc(streams.independent) != 'I') return 5;
    rewind(streams.locked);
    if (wide) {
        if (fgetwc(streams.locked) != L'A' || fgetwc(streams.locked) != L'B')
            return 6;
    } else {
        if (fgetc(streams.locked) != 'A' || fgetc(streams.locked) != 'B')
            return 7;
    }
    if (fclose(streams.independent) != 0 || fclose(streams.locked) != 0)
        return 8;
    return 0;
}

int main(void)
{
    int result = check_stream(0);
    return result == 0 ? check_stream(1) : result;
}
