/**
 * @file time.c
 * @brief Implements C89 calendar conversion and formatting.
 */

#include <string.h>
#include <errno.h>
#include <time.h>

#include "internal/time.h"

/** @brief Shared broken-down result overwritten by conversion functions. */
static struct tm wcrt_broken_down;
/** @brief Shared fixed-format result overwritten by text conversions. */
static char wcrt_time_text[26];

/** @brief Abbreviated C-locale weekday names. */
static const char *wcrt_short_days[] = {
    "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
/** @brief Full C-locale weekday names. */
static const char *wcrt_long_days[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday",
    "Saturday"
};
/** @brief Abbreviated C-locale month names. */
static const char *wcrt_short_months[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
/** @brief Full C-locale month names. */
static const char *wcrt_long_months[] = {
    "January", "February", "March", "April", "May", "June", "July",
    "August", "September", "October", "November", "December"
};

/** @brief Computes mathematical floor division for a positive divisor. */
static long long wcrt_floor_div(long long value, long long divisor)
{
    long long quotient = value / divisor;
    if (value % divisor < 0) {
        --quotient;
    }
    return quotient;
}

/** @brief Converts a civil date to days relative to the Unix epoch. */
static long long wcrt_days_from_civil(long long year, int month, int day)
{
    long long era;
    unsigned int year_of_era;
    unsigned int day_of_year;
    unsigned int day_of_era;

    year -= month <= 2;
    era = wcrt_floor_div(year, 400);
    year_of_era = (unsigned int)(year - era * 400);
    day_of_year = (153U * (unsigned int)(month + (month > 2 ? -3 : 9)) +
        2U) / 5U + (unsigned int)day - 1U;
    day_of_era = year_of_era * 365U + year_of_era / 4U -
        year_of_era / 100U + day_of_year;
    return era * 146097LL + (long long)day_of_era - 719468LL;
}

/** @brief Converts epoch-relative days to a normalized civil date. */
static void wcrt_civil_from_days(long long days, int *year, int *month,
    int *day)
{
    long long adjusted = days + 719468LL;
    long long era = wcrt_floor_div(adjusted, 146097LL);
    unsigned int day_of_era = (unsigned int)(adjusted - era * 146097LL);
    unsigned int year_of_era = (day_of_era - day_of_era / 1460U +
        day_of_era / 36524U - day_of_era / 146096U) / 365U;
    long long full_year = (long long)year_of_era + era * 400LL;
    unsigned int day_of_year = day_of_era -
        (365U * year_of_era + year_of_era / 4U - year_of_era / 100U);
    unsigned int month_piece = (5U * day_of_year + 2U) / 153U;

    *day = (int)(day_of_year - (153U * month_piece + 2U) / 5U + 1U);
    *month = (int)month_piece + (month_piece < 10U ? 3 : -9);
    full_year += *month <= 2;
    *year = (int)full_year;
}

/** @brief Populates a broken-down UTC-like value from epoch seconds. */
static struct tm *wcrt_break_down(time_t value, struct tm *destination)
{
    long long days = wcrt_floor_div(value, 86400LL);
    long long seconds = value - days * 86400LL;
    int year;
    int month;
    int day;
    long long year_start;

    wcrt_civil_from_days(days, &year, &month, &day);
    year_start = wcrt_days_from_civil(year, 1, 1);
    destination->tm_sec = (int)(seconds % 60);
    destination->tm_min = (int)((seconds / 60) % 60);
    destination->tm_hour = (int)(seconds / 3600);
    destination->tm_mday = day;
    destination->tm_mon = month - 1;
    destination->tm_year = year - 1900;
    destination->tm_wday = (int)((days + 4) % 7);
    if (destination->tm_wday < 0) {
        destination->tm_wday += 7;
    }
    destination->tm_yday = (int)(days - year_start);
    destination->tm_isdst = -1;
    return destination;
}

clock_t clock(void)
{
    return __wcrt_processor_clock();
}

double difftime(time_t end, time_t beginning)
{
    return (double)(end - beginning);
}

time_t time(time_t *destination)
{
    time_t value = __wcrt_wall_time();
    if (destination != NULL) {
        *destination = value;
    }
    return value;
}

wcrt_ms_int64 __cdecl _time64(wcrt_ms_int64 *destination)
{
    return time(destination);
}

struct tm *gmtime(const time_t *timer)
{
    if (timer == NULL) {
        return NULL;
    }
    return wcrt_break_down(*timer, &wcrt_broken_down);
}

struct tm *localtime(const time_t *timer)
{
    if (timer == NULL) {
        return NULL;
    }
    return wcrt_break_down(__wcrt_utc_to_local(*timer), &wcrt_broken_down);
}

errno_t __cdecl _localtime64_s(
    struct tm *destination, const wcrt_ms_int64 *timer)
{
    time_t utc;
    time_t local;
    int daylight;
    if (destination == NULL) return errno = EINVAL;
    utc = timer != NULL ? *timer : -1;
    if (utc < 0 || utc > 32536799999LL ||
        !__wcrt_utc_to_local_calendar(utc, &local, &daylight)) {
        memset(destination, -1, sizeof(*destination));
        return errno = EINVAL;
    }
    wcrt_break_down(local, destination);
    destination->tm_isdst = daylight;
    return 0;
}

errno_t __cdecl _localtime32_s(struct tm *destination, const long *timer)
{
    wcrt_ms_int64 wide;
    if (destination == NULL || timer == NULL)
        return _localtime64_s(destination, NULL);
    wide = *timer;
    return _localtime64_s(destination, &wide);
}

/** @brief Normalizes calendar arithmetic before timezone conversion. */
static time_t wcrt_local_calendar_seconds(const struct tm *broken_down)
{
    long long total_months;
    long long year;
    int month;
    long long seconds;
    long long days;
    time_t local_value;
    total_months = ((long long)broken_down->tm_year + 1900LL) * 12LL +
        broken_down->tm_mon;
    year = wcrt_floor_div(total_months, 12LL);
    month = (int)(total_months - year * 12LL) + 1;
    days = wcrt_days_from_civil(year, month, 1) +
        (long long)broken_down->tm_mday - 1LL;
    seconds = (long long)broken_down->tm_hour * 3600LL +
        (long long)broken_down->tm_min * 60LL + broken_down->tm_sec;
    days += wcrt_floor_div(seconds, 86400LL);
    seconds -= wcrt_floor_div(seconds, 86400LL) * 86400LL;
    local_value = (time_t)(days * 86400LL + seconds);
    return local_value;
}

time_t mktime(struct tm *broken_down)
{
    time_t local_value;
    time_t utc_value;
    struct tm normalized;
    if (broken_down == NULL) return (time_t)-1;
    local_value = wcrt_local_calendar_seconds(broken_down);
    utc_value = __wcrt_local_to_utc(local_value);
    if (utc_value == (time_t)-1) {
        return (time_t)-1;
    }
    normalized = *localtime(&utc_value);
    *broken_down = normalized;
    return utc_value;
}

/** @brief Narrows a calendar result within the selected nonnegative range. */
static long wcrt_narrow_calendar(time_t value)
{
    if (value < 0 || value > 2147483647LL) {
        errno = EINVAL;
        return -1;
    }
    return (long)value;
}

long __cdecl wcrt_time32(long *destination)
{
    long value = wcrt_narrow_calendar(time(NULL));
    if (destination != NULL) *destination = value;
    return value;
}

double __cdecl wcrt_difftime32(long end, long beginning)
{
    return (double)end - (double)beginning;
}

long __cdecl wcrt_mktime32(struct tm *broken_down)
{
    struct tm copy;
    time_t local_value;
    time_t result;
    long narrowed;
    if (broken_down == NULL) { errno = EINVAL; return -1; }
    copy = *broken_down;
    local_value = wcrt_local_calendar_seconds(&copy);
    if (local_value < -11644473600LL || local_value > 32535215999LL) {
        errno = EINVAL;
        return -1;
    }
    result = mktime(&copy);
    narrowed = wcrt_narrow_calendar(result);
    if (narrowed < 0) return -1;
    *broken_down = copy;
    return narrowed;
}

struct tm *__cdecl wcrt_gmtime32(const long *timer)
{
    time_t wide;
    if (timer == NULL || *timer < 0) { errno = EINVAL; return NULL; }
    wide = *timer;
    return gmtime(&wide);
}

struct tm *__cdecl wcrt_localtime32(const long *timer)
{
    time_t wide;
    if (timer == NULL || *timer < 0) { errno = EINVAL; return NULL; }
    wide = *timer;
    return localtime(&wide);
}

char *__cdecl wcrt_ctime32(const long *timer)
{
    time_t wide;
    if (timer == NULL || *timer < 0) { errno = EINVAL; return NULL; }
    wide = *timer;
    return ctime(&wide);
}

/** @brief Writes exactly two decimal digits. */
static void wcrt_two_digits(char *output, int value)
{
    output[0] = (char)('0' + value / 10 % 10);
    output[1] = (char)('0' + value % 10);
}

char *asctime(const struct tm *broken_down)
{
    int year;
    if (broken_down == NULL || broken_down->tm_wday < 0 ||
        broken_down->tm_wday > 6 || broken_down->tm_mon < 0 ||
        broken_down->tm_mon > 11) {
        return NULL;
    }
    memcpy(wcrt_time_text, wcrt_short_days[broken_down->tm_wday], 3);
    wcrt_time_text[3] = ' ';
    memcpy(wcrt_time_text + 4, wcrt_short_months[broken_down->tm_mon], 3);
    wcrt_time_text[7] = ' ';
    wcrt_time_text[8] = broken_down->tm_mday < 10 ? ' ' :
        (char)('0' + broken_down->tm_mday / 10 % 10);
    wcrt_time_text[9] = (char)('0' + broken_down->tm_mday % 10);
    wcrt_time_text[10] = ' ';
    wcrt_two_digits(wcrt_time_text + 11, broken_down->tm_hour);
    wcrt_time_text[13] = ':';
    wcrt_two_digits(wcrt_time_text + 14, broken_down->tm_min);
    wcrt_time_text[16] = ':';
    wcrt_two_digits(wcrt_time_text + 17, broken_down->tm_sec);
    wcrt_time_text[19] = ' ';
    year = broken_down->tm_year + 1900;
    wcrt_time_text[20] = (char)('0' + year / 1000 % 10);
    wcrt_time_text[21] = (char)('0' + year / 100 % 10);
    wcrt_time_text[22] = (char)('0' + year / 10 % 10);
    wcrt_time_text[23] = (char)('0' + year % 10);
    wcrt_time_text[24] = '\n';
    wcrt_time_text[25] = '\0';
    return wcrt_time_text;
}

char *ctime(const time_t *timer)
{
    struct tm *value = localtime(timer);
    return value == NULL ? NULL : asctime(value);
}

/** @brief Appends text to a bounded strftime destination. */
static int wcrt_append_text(char *destination, size_t capacity,
    size_t *length, const char *text)
{
    while (*text != '\0') {
        if (*length + 1 >= capacity) {
            return 0;
        }
        destination[(*length)++] = *text++;
    }
    return 1;
}

/** @brief Appends a zero-padded decimal field. */
static int wcrt_append_number(char *destination, size_t capacity,
    size_t *length, int value, int width)
{
    char digits[12];
    int index;
    for (index = width - 1; index >= 0; --index) {
        digits[index] = (char)('0' + value % 10);
        value /= 10;
    }
    digits[width] = '\0';
    return wcrt_append_text(destination, capacity, length, digits);
}

/** @brief Appends a space-padded two-character decimal field. */
static int wcrt_append_space_number(char *destination, size_t capacity,
    size_t *length, int value)
{
    char digits[3];
    digits[0] = value < 10 ? ' ' : (char)('0' + value / 10 % 10);
    digits[1] = (char)('0' + value % 10);
    digits[2] = '\0';
    return wcrt_append_text(destination, capacity, length, digits);
}

/** @brief Returns whether a proleptic Gregorian year is a leap year. */
static int wcrt_is_leap_year(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

/** @brief Returns the number of ISO weeks for a year with known January 1. */
static int wcrt_iso_weeks(int year, int january_first)
{
    return january_first == 4 ||
        (january_first == 3 && wcrt_is_leap_year(year)) ? 53 : 52;
}

/** @brief Calculates ISO week-year and week from a broken-down date. */
static void wcrt_iso_week(const struct tm *value, int *week_year, int *week)
{
    int year = value->tm_year + 1900;
    int weekday = value->tm_wday == 0 ? 7 : value->tm_wday;
    int january_first = (value->tm_wday - value->tm_yday % 7 + 7) % 7;
    int result = (value->tm_yday + 10 - weekday) / 7;
    int weeks = wcrt_iso_weeks(year, january_first);

    if (result < 1) {
        int previous = year - 1;
        int days = wcrt_is_leap_year(previous) ? 366 : 365;
        int previous_first = (january_first - days % 7 + 7) % 7;
        *week_year = previous;
        *week = wcrt_iso_weeks(previous, previous_first);
    } else if (result > weeks) {
        *week_year = year + 1;
        *week = 1;
    } else {
        *week_year = year;
        *week = result;
    }
}

size_t strftime(char *destination, size_t capacity, const char *format,
    const struct tm *value)
{
    size_t length = 0;
    if (capacity == 0 || destination == NULL || format == NULL ||
        value == NULL) {
        return 0;
    }
    while (*format != '\0') {
        char conversion;
        int number = 0;
        int width = 2;
        const char *text = NULL;
        if (*format != '%') {
            char literal[2] = {*format++, '\0'};
            if (!wcrt_append_text(destination, capacity, &length, literal)) {
                return 0;
            }
            continue;
        }
        conversion = *++format;
        if (conversion == '\0') {
            return 0;
        }
        if (conversion == 'E' || conversion == 'O') {
            conversion = *++format;
            if (conversion == '\0') return 0;
        }
        ++format;
        switch (conversion) {
        case 'a': text = wcrt_short_days[value->tm_wday]; break;
        case 'A': text = wcrt_long_days[value->tm_wday]; break;
        case 'b': text = wcrt_short_months[value->tm_mon]; break;
        case 'B': text = wcrt_long_months[value->tm_mon]; break;
        case 'C': number = (value->tm_year + 1900) / 100; break;
        case 'd': number = value->tm_mday; break;
        case 'e':
            if (!wcrt_append_space_number(destination, capacity, &length,
                value->tm_mday)) return 0;
            continue;
        case 'H': number = value->tm_hour; break;
        case 'I':
            number = value->tm_hour % 12;
            if (number == 0) number = 12;
            break;
        case 'j': number = value->tm_yday + 1; width = 3; break;
        case 'm': number = value->tm_mon + 1; break;
        case 'M': number = value->tm_min; break;
        case 'p': text = value->tm_hour < 12 ? "AM" : "PM"; break;
        case 'S': number = value->tm_sec; break;
        case 'u': number = value->tm_wday == 0 ? 7 : value->tm_wday;
            width = 1; break;
        case 'U': number = (value->tm_yday + 7 - value->tm_wday) / 7; break;
        case 'w': number = value->tm_wday; width = 1; break;
        case 'W':
            number = (value->tm_yday + 7 -
                ((value->tm_wday + 6) % 7)) / 7;
            break;
        case 'y': number = (value->tm_year + 1900) % 100; break;
        case 'Y': number = value->tm_year + 1900; width = 4; break;
        case 'g': {
            int week_year;
            int week;
            wcrt_iso_week(value, &week_year, &week);
            (void)week;
            number = week_year % 100;
            break;
        }
        case 'G': {
            int week_year;
            int week;
            wcrt_iso_week(value, &week_year, &week);
            (void)week;
            number = week_year;
            width = 4;
            break;
        }
        case 'V': {
            int week_year;
            wcrt_iso_week(value, &week_year, &number);
            (void)week_year;
            break;
        }
        case 'Z': text = value->tm_isdst < 0 ? "" : "Local"; break;
        case 'z': text = ""; break;
        case '%': text = "%"; break;
        case 'h': text = wcrt_short_months[value->tm_mon]; break;
        case 'n': text = "\n"; break;
        case 't': text = "\t"; break;
        case 'D':
            if (strftime(destination + length, capacity - length,
                "%m/%d/%y", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'F':
            if (strftime(destination + length, capacity - length,
                "%Y-%m-%d", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'r':
            if (strftime(destination + length, capacity - length,
                "%I:%M:%S %p", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'R':
            if (strftime(destination + length, capacity - length,
                "%H:%M", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'T':
            if (strftime(destination + length, capacity - length,
                "%H:%M:%S", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'x':
            if (strftime(destination + length, capacity - length,
                "%m/%d/%y", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'X':
            if (strftime(destination + length, capacity - length,
                "%H:%M:%S", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        case 'c':
            if (strftime(destination + length, capacity - length,
                "%a %b %d %H:%M:%S %Y", value) == 0) return 0;
            length += strlen(destination + length);
            continue;
        default: return 0;
        }
        if (text != NULL) {
            if (!wcrt_append_text(destination, capacity, &length, text)) {
                return 0;
            }
        } else if (!wcrt_append_number(destination, capacity, &length,
            number, width)) {
            return 0;
        }
    }
    destination[length] = '\0';
    return length;
}
