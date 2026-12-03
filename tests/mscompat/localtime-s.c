/** @file localtime-s.c @brief Checks caller-owned local calendar conversion. */
#include <errno.h>
#include <string.h>
#include <time.h>

static int failed(const struct tm *value)
{
    return value->tm_sec == -1 && value->tm_min == -1 && value->tm_hour == -1 &&
        value->tm_mday == -1 && value->tm_mon == -1 && value->tm_year == -1 &&
        value->tm_wday == -1 && value->tm_yday == -1 && value->tm_isdst == -1;
}

int main(void)
{
    wcrt_ms_int64 seconds = 0;
    time_t selected = 0;
    const long narrow = 0;
    struct tm value;
    struct tm other;
    struct tm previous;
    struct tm *shared = gmtime(&selected);

    if (shared == NULL) return 1;
    previous = *shared;
    errno = EDOM;
    if (localtime_s(&value, &selected) != 0 || errno != EDOM ||
        _localtime32_s(&other, &narrow) != 0 ||
        memcmp(&value, &other, sizeof(value)))
        return 2;
    if ((value.tm_year != 69 && value.tm_year != 70) || value.tm_sec != 0 ||
        value.tm_hour < 0 || value.tm_hour > 23 || value.tm_isdst < 0 ||
        value.tm_isdst > 1) return 3;
    seconds = 2147483648LL;
    if (_localtime64_s(&other, &seconds) != 0 || other.tm_year != 138 ||
        !memcmp(&value, &other, sizeof(value)) ||
        memcmp(&previous, shared, sizeof(previous)))
        return 4;
    seconds = 32536799999LL;
    if (_localtime64_s(&other, &seconds) != 0 || other.tm_year != 1101)
        return 5;
    ++seconds;
    if (_localtime64_s(&other, &seconds) != EINVAL || errno != EINVAL ||
        !failed(&other))
        return 6;
    seconds = -1;
    if (_localtime64_s(&other, &seconds) != EINVAL || !failed(&other)) return 7;
    if (_localtime64_s(NULL, &seconds) != EINVAL) return 8;
    other = value;
    if (_localtime64_s(&other, NULL) != EINVAL || !failed(&other)) return 9;
    return 0;
}
