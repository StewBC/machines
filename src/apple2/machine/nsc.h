#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * Dallas DS1216 No-Slot Clock, as wired under an Apple //e CD ROM.
 * A2 high resets the matcher or shifts a data bit out on D0.
 * A2 low shifts A0 in (pattern, then a time write).
 * Readout is 24-hour BCD host local time plus offset_seconds, latched
 * when the 64-bit pattern matches.
 */

typedef struct apple2_nsc_civil {
    int year;        /* full year, e.g. 2026 */
    int month;       /* 1-12 */
    int day;         /* 1-31 */
    int wday;        /* 0 = Sunday .. 6 = Saturday */
    int hour;        /* 0-23 */
    int minute;      /* 0-59 */
    int second;      /* 0-59 */
    int centisecond; /* 0-99 */
} apple2_nsc_civil;

typedef void (*apple2_nsc_now_fn)(apple2_nsc_civil *out, void *user);

typedef struct apple2_nsc {
    bool present;
    bool clock_register; /* pattern matched; shifting the 8 data bytes */
    bool write_enabled;  /* pattern compare still armed */
    uint8_t data_reads;
    uint8_t data_writes;
    uint64_t clock_reg;
    uint64_t clock_mask;
    uint64_t compare_mask;
    int64_t offset_seconds; /* added to host (or injected) time */
    apple2_nsc_now_fn now_fn; /* NULL = host local time. Not snapshotted. */
    void *now_user;
} apple2_nsc;

/* Idle matcher. Keeps present, offset, and the injected clock. */
void apple2_nsc_reset_protocol(apple2_nsc *nsc);

/*
 * One ROM-socket access. is_write means the CPU is storing, so *data is
 * not the value returned to the CPU. Returns true when *data D0 changed.
 */
bool apple2_nsc_access(
    apple2_nsc *nsc,
    uint16_t address,
    uint8_t *data,
    bool is_write);
