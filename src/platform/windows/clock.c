/**
 * @file clock.c
 * @brief Implements wall and process clocks with Windows FILETIME APIs.
 */

#define WCRT_POSIX 1

#include <errno.h>
#include <sys/time.h>

#include "../../internal/time.h"

#if defined(__TINYC__) || defined(__GNUC__)
#define WCRT_WINAPI __attribute__((stdcall))
#else
#define WCRT_WINAPI __stdcall
#endif

#define WCRT_EPOCH_TICKS 116444736000000000ULL

/** @brief Windows 100-nanosecond timestamp halves. */
struct wcrt_file_time {
    unsigned long low;
    unsigned long high;
};

/** @brief Windows civil timestamp and recurring timezone transition date. */
struct wcrt_system_time {
    unsigned short year;
    unsigned short month;
    unsigned short day_of_week;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short milliseconds;
};

/** @brief Standard and daylight offsets returned by the Windows timezone API.
 */
struct wcrt_time_zone {
    long bias;
    wchar_t standard_name[32];
    struct wcrt_system_time standard_date;
    long standard_bias;
    wchar_t daylight_name[32];
    struct wcrt_system_time daylight_date;
    long daylight_bias;
};

__declspec(dllimport) void WCRT_WINAPI GetSystemTimeAsFileTime(
    struct wcrt_file_time *value);
__declspec(dllimport) void *WCRT_WINAPI GetCurrentProcess(void);
__declspec(dllimport) int WCRT_WINAPI GetProcessTimes(void *process,
    struct wcrt_file_time *creation, struct wcrt_file_time *exit_time,
    struct wcrt_file_time *kernel, struct wcrt_file_time *user);
__declspec(dllimport) int WCRT_WINAPI FileTimeToLocalFileTime(
    const struct wcrt_file_time *utc, struct wcrt_file_time *local);
__declspec(dllimport) int WCRT_WINAPI LocalFileTimeToFileTime(
    const struct wcrt_file_time *local, struct wcrt_file_time *utc);
__declspec(dllimport) int WCRT_WINAPI FileTimeToSystemTime(
    const struct wcrt_file_time *file, struct wcrt_system_time *system);
__declspec(dllimport) int WCRT_WINAPI SystemTimeToFileTime(
    const struct wcrt_system_time *system, struct wcrt_file_time *file);
__declspec(dllimport) unsigned long WCRT_WINAPI GetTimeZoneInformation(
    struct wcrt_time_zone *zone);
__declspec(dllimport) int WCRT_WINAPI SystemTimeToTzSpecificLocalTime(
    const struct wcrt_time_zone *zone, const struct wcrt_system_time *utc,
    struct wcrt_system_time *local);

/** @brief Combines a Windows FILETIME into an unsigned tick count. */
static unsigned long long wcrt_file_ticks(const struct wcrt_file_time *value)
{
    return ((unsigned long long)value->high << 32) | value->low;
}

/** @brief Splits an unsigned tick count into a Windows FILETIME. */
static void wcrt_store_ticks(struct wcrt_file_time *value,
    unsigned long long ticks)
{
    value->low = (unsigned long)ticks;
    value->high = (unsigned long)(ticks >> 32);
}

time_t __wcrt_wall_time(void)
{
    struct wcrt_file_time value;
    GetSystemTimeAsFileTime(&value);
    return (time_t)(wcrt_file_ticks(&value) / 10000000ULL) - 11644473600LL;
}

int gettimeofday(struct timeval *time_value, void *timezone)
{
    struct wcrt_file_time value;
    unsigned long long ticks;
    (void)timezone;
    if (time_value == NULL) {
        errno = EINVAL;
        return -1;
    }
    GetSystemTimeAsFileTime(&value);
    ticks = wcrt_file_ticks(&value);
    if (ticks < WCRT_EPOCH_TICKS) ticks = WCRT_EPOCH_TICKS;
    ticks -= WCRT_EPOCH_TICKS;
    time_value->tv_sec = (time_t)(ticks / 10000000ULL);
    time_value->tv_usec = (suseconds_t)((ticks % 10000000ULL) / 10ULL);
    return 0;
}

clock_t __wcrt_processor_clock(void)
{
    struct wcrt_file_time creation;
    struct wcrt_file_time exit_time;
    struct wcrt_file_time kernel;
    struct wcrt_file_time user;
    unsigned long long ticks;

    if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit_time, &kernel,
        &user)) {
        return (clock_t)-1;
    }
    ticks = wcrt_file_ticks(&kernel) + wcrt_file_ticks(&user);
    return (clock_t)(ticks / 10000ULL);
}

time_t __wcrt_utc_to_local(time_t utc)
{
    struct wcrt_file_time input;
    struct wcrt_file_time output;
    unsigned long long ticks = (unsigned long long)utc * 10000000ULL +
        WCRT_EPOCH_TICKS;
    wcrt_store_ticks(&input, ticks);
    if (!FileTimeToLocalFileTime(&input, &output)) {
        return utc;
    }
    return (time_t)(wcrt_file_ticks(&output) / 10000000ULL) - 11644473600LL;
}

int __wcrt_utc_to_local_calendar(time_t utc, time_t *local, int *daylight)
{
    struct wcrt_file_time file;
    struct wcrt_system_time utc_fields;
    struct wcrt_system_time local_fields;
    struct wcrt_time_zone zone;

    wcrt_store_ticks(
        &file, (unsigned long long)utc * 10000000ULL + WCRT_EPOCH_TICKS);
    if (!FileTimeToSystemTime(&file, &utc_fields) ||
        GetTimeZoneInformation(&zone) == 0xffffffffUL ||
        !SystemTimeToTzSpecificLocalTime(&zone, &utc_fields, &local_fields) ||
        !SystemTimeToFileTime(&local_fields, &file)) return 0;
    *local = (time_t)(wcrt_file_ticks(&file) / 10000000ULL) - 11644473600LL;
    *daylight = zone.standard_date.month != 0 &&
                zone.daylight_date.month != 0 &&
                zone.standard_bias != zone.daylight_bias &&
                utc - *local == ((time_t)zone.bias + zone.daylight_bias) * 60;
    return 1;
}

time_t __wcrt_local_to_utc(time_t local)
{
    struct wcrt_file_time input;
    struct wcrt_file_time output;
    unsigned long long ticks = (unsigned long long)local * 10000000ULL +
        WCRT_EPOCH_TICKS;
    wcrt_store_ticks(&input, ticks);
    if (!LocalFileTimeToFileTime(&input, &output)) {
        return (time_t)-1;
    }
    return (time_t)(wcrt_file_ticks(&output) / 10000000ULL) - 11644473600LL;
}
