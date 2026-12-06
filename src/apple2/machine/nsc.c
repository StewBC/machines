#include "nsc.h"

#include <string.h>
#include <time.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

/* LSB first: C5 3A A3 5C C5 3A A3 5C. */
static const uint64_t NSC_PATTERN = 0x5CA33AC55CA33AC5ULL;

void apple2_nsc_reset_protocol(apple2_nsc *nsc)
{
    if (nsc == NULL) {
        return;
    }
    nsc->clock_register = false;
    nsc->write_enabled = true;
    nsc->data_reads = 0;
    nsc->data_writes = 0;
    nsc->clock_reg = 0;
    nsc->clock_mask = 1;
    nsc->compare_mask = 1;
}

static int nsc_from_bcd(uint8_t value, int *out)
{
    int hi = (int)((value >> 4) & 0x0Fu);
    int lo = (int)(value & 0x0Fu);

    if (hi > 9 || lo > 9 || out == NULL) {
        return 0;
    }
    *out = hi * 10 + lo;
    return 1;
}

static uint8_t nsc_to_bcd(int value)
{
    if (value < 0) {
        value = 0;
    }
    if (value > 99) {
        value = value % 100;
    }
    return (uint8_t)(((value / 10) << 4) | (value % 10));
}

static void nsc_host_civil(apple2_nsc_civil *out)
{
    memset(out, 0, sizeof(*out));
#if defined(_WIN32)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        out->year = (int)st.wYear;
        out->month = (int)st.wMonth;
        out->day = (int)st.wDay;
        out->wday = (int)st.wDayOfWeek;
        out->hour = (int)st.wHour;
        out->minute = (int)st.wMinute;
        out->second = (int)st.wSecond;
        out->centisecond = ((int)st.wMilliseconds / 10) % 100;
    }
#else
    {
        struct timespec ts;
        time_t sec;
        struct tm tm_value;

        if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
            sec = time(NULL);
            ts.tv_nsec = 0;
        } else {
            sec = (time_t)ts.tv_sec;
        }
        if (sec == (time_t)-1 || localtime_r(&sec, &tm_value) == NULL) {
            return;
        }
        out->year = tm_value.tm_year + 1900;
        out->month = tm_value.tm_mon + 1;
        out->day = tm_value.tm_mday;
        out->wday = tm_value.tm_wday;
        out->hour = tm_value.tm_hour;
        out->minute = tm_value.tm_min;
        out->second = tm_value.tm_sec;
        out->centisecond = (int)((ts.tv_nsec / 10000000L) % 100);
    }
#endif
}

static bool nsc_civil_to_time(const apple2_nsc_civil *civil, time_t *out)
{
    struct tm tm_value;

    if (civil == NULL || out == NULL) {
        return false;
    }
    memset(&tm_value, 0, sizeof(tm_value));
    tm_value.tm_year = civil->year - 1900;
    tm_value.tm_mon = civil->month - 1;
    tm_value.tm_mday = civil->day;
    tm_value.tm_hour = civil->hour;
    tm_value.tm_min = civil->minute;
    tm_value.tm_sec = civil->second;
    tm_value.tm_isdst = -1;
    *out = mktime(&tm_value);
    return *out != (time_t)-1;
}

static void nsc_base_civil(const apple2_nsc *nsc, apple2_nsc_civil *out)
{
    if (nsc->now_fn != NULL) {
        nsc->now_fn(out, nsc->now_user);
        return;
    }
    nsc_host_civil(out);
}

static void nsc_current_civil(const apple2_nsc *nsc, apple2_nsc_civil *out)
{
    apple2_nsc_civil base;
    time_t when;
    struct tm tm_value;

    nsc_base_civil(nsc, &base);
    if (nsc->offset_seconds == 0) {
        *out = base;
        return;
    }
    if (!nsc_civil_to_time(&base, &when)) {
        *out = base;
        return;
    }
    when += (time_t)nsc->offset_seconds;
#if defined(_WIN32)
    if (localtime_s(&tm_value, &when) != 0) {
        *out = base;
        return;
    }
#else
    if (localtime_r(&when, &tm_value) == NULL) {
        *out = base;
        return;
    }
#endif
    out->year = tm_value.tm_year + 1900;
    out->month = tm_value.tm_mon + 1;
    out->day = tm_value.tm_mday;
    out->wday = tm_value.tm_wday;
    out->hour = tm_value.tm_hour;
    out->minute = tm_value.tm_min;
    out->second = tm_value.tm_sec;
    out->centisecond = base.centisecond;
}

static void nsc_populate(apple2_nsc *nsc)
{
    apple2_nsc_civil now;
    uint8_t bytes[8];
    int i;

    nsc_current_civil(nsc, &now);
    bytes[0] = nsc_to_bcd(now.centisecond);
    bytes[1] = nsc_to_bcd(now.second);
    bytes[2] = nsc_to_bcd(now.minute);
    bytes[3] = nsc_to_bcd(now.hour); /* bit 7 clear: 24-hour */
    bytes[4] = nsc_to_bcd(now.wday + 1); /* 1 = Sunday */
    bytes[5] = nsc_to_bcd(now.day);
    bytes[6] = nsc_to_bcd(now.month);
    bytes[7] = nsc_to_bcd(now.year % 100);
    nsc->clock_reg = 0;
    for (i = 0; i < 8; ++i) {
        nsc->clock_reg |= (uint64_t)bytes[i] << (8 * i);
    }
    nsc->clock_mask = 1;
}

static int nsc_expand_year(int yy)
{
    if (yy >= 70) {
        return 1900 + yy;
    }
    return 2000 + yy;
}

static int nsc_decode_hour(uint8_t raw, int *hour_out)
{
    if ((raw & 0x80u) == 0) {
        int hour;
        if (!nsc_from_bcd((uint8_t)(raw & 0x3Fu), &hour) || hour > 23) {
            return 0;
        }
        *hour_out = hour;
        return 1;
    }
    {
        int units = (int)(raw & 0x0Fu);
        int tens = (int)((raw >> 4) & 0x01u);
        int pm = (raw & 0x20u) != 0;
        int hour;
        if (units > 9) {
            return 0;
        }
        hour = tens * 10 + units;
        if (hour < 1 || hour > 12) {
            return 0;
        }
        if (hour == 12) {
            hour = 0;
        }
        if (pm) {
            hour += 12;
        }
        *hour_out = hour;
        return 1;
    }
}

static void nsc_commit_write(apple2_nsc *nsc)
{
    uint8_t bytes[8];
    int i;
    int second;
    int minute;
    int hour;
    int day;
    int month;
    int year;
    apple2_nsc_civil written;
    apple2_nsc_civil base;
    time_t written_time;
    time_t base_time;

    for (i = 0; i < 8; ++i) {
        bytes[i] = (uint8_t)((nsc->clock_reg >> (8 * i)) & 0xFFu);
    }
    if (!nsc_from_bcd(bytes[1], &second) || second > 59 ||
        !nsc_from_bcd(bytes[2], &minute) || minute > 59 ||
        !nsc_decode_hour(bytes[3], &hour) ||
        !nsc_from_bcd(bytes[5], &day) || day < 1 || day > 31 ||
        !nsc_from_bcd(bytes[6], &month) || month < 1 || month > 12 ||
        !nsc_from_bcd(bytes[7], &year)) {
        return;
    }
    memset(&written, 0, sizeof(written));
    written.year = nsc_expand_year(year);
    written.month = month;
    written.day = day;
    written.hour = hour;
    written.minute = minute;
    written.second = second;
    nsc_base_civil(nsc, &base);
    if (!nsc_civil_to_time(&written, &written_time) ||
        !nsc_civil_to_time(&base, &base_time)) {
        return;
    }
    nsc->offset_seconds = (int64_t)(written_time - base_time);
}

static bool nsc_advance_mask(uint64_t *mask)
{
    *mask <<= 1;
    if (*mask == 0) {
        *mask = 1;
        return true;
    }
    return false;
}

static bool nsc_read_cycle(apple2_nsc *nsc, uint8_t *data, bool is_write)
{
    if (!nsc->clock_register) {
        nsc->compare_mask = 1;
        nsc->write_enabled = true;
        return false;
    }
    if (!is_write && data != NULL) {
        if ((nsc->clock_reg & nsc->clock_mask) != 0) {
            *data = (uint8_t)(*data | 0x01u);
        } else {
            *data = (uint8_t)(*data & 0xFEu);
        }
    }
    if (nsc->data_reads < 255u) {
        nsc->data_reads++;
    }
    if (nsc_advance_mask(&nsc->clock_mask)) {
        nsc->clock_register = false;
    }
    return !is_write;
}

static void nsc_write_cycle(apple2_nsc *nsc, uint16_t address)
{
    int bit = (int)(address & 0x0001u);

    if (!nsc->write_enabled) {
        return;
    }
    if (!nsc->clock_register) {
        int expect = ((NSC_PATTERN & nsc->compare_mask) != 0) ? 1 : 0;
        if (expect != bit) {
            nsc->write_enabled = false;
            return;
        }
        if (nsc_advance_mask(&nsc->compare_mask)) {
            nsc->clock_register = true;
            nsc->data_reads = 0;
            nsc->data_writes = 0;
            nsc_populate(nsc);
        }
        return;
    }

    if (bit) {
        nsc->clock_reg |= nsc->clock_mask;
    } else {
        nsc->clock_reg &= ~nsc->clock_mask;
    }
    if (nsc->data_writes < 255u) {
        nsc->data_writes++;
    }
    if (nsc_advance_mask(&nsc->clock_mask)) {
        nsc->clock_register = false;
        if (nsc->data_reads == 0) {
            nsc_commit_write(nsc);
        }
    }
}

bool apple2_nsc_access(
    apple2_nsc *nsc,
    uint16_t address,
    uint8_t *data,
    bool is_write)
{
    if (nsc == NULL) {
        return false;
    }
    if ((address & 0x0004u) != 0) {
        return nsc_read_cycle(nsc, data, is_write);
    }
    nsc_write_cycle(nsc, address);
    return false;
}
