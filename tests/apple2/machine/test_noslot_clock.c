#include "apple2.h"
#include "apple2_snapshot.h"
#include "softswitch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const uint64_t NSC_PATTERN = 0x5CA33AC55CA33AC5ULL;

static apple2_nsc_civil g_now;

static void fail(const char *msg)
{
    fprintf(stderr, "FAIL: %s\n", msg);
    exit(1);
}

static void expect_true(const char *name, int cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", name);
        exit(1);
    }
}

static void expect_u8(const char *name, unsigned expect, unsigned got)
{
    if (expect != got) {
        fprintf(stderr, "FAIL: %s: expected %02x got %02x\n", name, expect, got);
        exit(1);
    }
}

static void expect_u64(const char *name, uint64_t expect, uint64_t got)
{
    if (expect != got) {
        fprintf(stderr, "FAIL: %s: expected %llx got %llx\n",
            name,
            (unsigned long long)expect,
            (unsigned long long)got);
        exit(1);
    }
}

static void fixed_now(apple2_nsc_civil *out, void *user)
{
    (void)user;
    *out = g_now;
}

static uint8_t to_bcd(int value)
{
    return (uint8_t)(((value / 10) << 4) | (value % 10));
}

static void fill_now(int hour, int minute, int second)
{
    struct tm tm_value;
    time_t when;

    memset(&g_now, 0, sizeof(g_now));
    memset(&tm_value, 0, sizeof(tm_value));
    tm_value.tm_year = 2026 - 1900;
    tm_value.tm_mon = 6 - 1;
    tm_value.tm_mday = 15;
    tm_value.tm_hour = hour;
    tm_value.tm_min = minute;
    tm_value.tm_sec = second;
    tm_value.tm_isdst = -1;
    when = mktime(&tm_value);
    if (when == (time_t)-1) {
        fail("mktime");
    }
    g_now.year = tm_value.tm_year + 1900;
    g_now.month = tm_value.tm_mon + 1;
    g_now.day = tm_value.tm_mday;
    g_now.wday = tm_value.tm_wday;
    g_now.hour = tm_value.tm_hour;
    g_now.minute = tm_value.tm_min;
    g_now.second = tm_value.tm_sec;
    g_now.centisecond = 43;
}

static uint8_t lda_abs(apple2_t *m, uint16_t address)
{
    m->ram_main[0x0800] = 0xADu;
    m->ram_main[0x0801] = (uint8_t)address;
    m->ram_main[0x0802] = (uint8_t)(address >> 8);
    m->cpu.cpu.pc = 0x0800u;
    m->cpu.cpu.I = 1;
    if (apple2_step_instruction(m) == 0) {
        fail("lda step");
    }
    return m->cpu.cpu.A;
}

static void nsc_arm_reset(apple2_t *m, uint16_t base)
{
    (void)lda_abs(m, (uint16_t)(base + 4u));
}

static void nsc_pattern_from(apple2_t *m, uint16_t base, int start, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        unsigned bit = (unsigned)((NSC_PATTERN >> (start + i)) & 1u);
        (void)lda_abs(m, (uint16_t)(base + bit));
    }
}

static void nsc_pattern(apple2_t *m, uint16_t base)
{
    nsc_pattern_from(m, base, 0, 64);
}

static void nsc_read_bytes(apple2_t *m, uint16_t data_addr, uint8_t out[8])
{
    int byte_i;
    int bit_i;
    uint8_t rom = apple2_debug_read(m, data_addr);

    for (byte_i = 0; byte_i < 8; ++byte_i) {
        uint8_t value = 0;
        for (bit_i = 0; bit_i < 8; ++bit_i) {
            uint8_t sample = lda_abs(m, data_addr);
            if ((sample & 0xFEu) != (rom & 0xFEu)) {
                fprintf(stderr, "FAIL: ROM bits 1-7 at %04x: rom %02x sample %02x\n",
                    data_addr, rom, sample);
                exit(1);
            }
            value = (uint8_t)((value >> 1) | (uint8_t)((sample & 1u) << 7));
        }
        out[byte_i] = value;
    }
}

static void nsc_write_bytes(apple2_t *m, uint16_t base, const uint8_t bytes[8])
{
    int byte_i;
    int bit_i;

    for (byte_i = 0; byte_i < 8; ++byte_i) {
        uint8_t value = bytes[byte_i];
        for (bit_i = 0; bit_i < 8; ++bit_i) {
            /* Drivers shift time in with reads: A0 is the bit, A2 stays low. */
            (void)lda_abs(m, (uint16_t)(base + (value & 1u)));
            value = (uint8_t)(value >> 1);
        }
    }
}

static void expect_clock(const char *name, const apple2_nsc_civil *civil, const uint8_t got[8])
{
    char label[64];
    snprintf(label, sizeof(label), "%s cs", name);
    expect_u8(label, to_bcd(civil->centisecond), got[0]);
    snprintf(label, sizeof(label), "%s sec", name);
    expect_u8(label, to_bcd(civil->second), got[1]);
    snprintf(label, sizeof(label), "%s min", name);
    expect_u8(label, to_bcd(civil->minute), got[2]);
    snprintf(label, sizeof(label), "%s hour", name);
    expect_u8(label, to_bcd(civil->hour), got[3]);
    snprintf(label, sizeof(label), "%s dow", name);
    expect_u8(label, to_bcd(civil->wday + 1), got[4]);
    snprintf(label, sizeof(label), "%s day", name);
    expect_u8(label, to_bcd(civil->day), got[5]);
    snprintf(label, sizeof(label), "%s month", name);
    expect_u8(label, to_bcd(civil->month), got[6]);
    snprintf(label, sizeof(label), "%s year", name);
    expect_u8(label, to_bcd(civil->year % 100), got[7]);
}

static void boot(apple2_t *m, bool present)
{
    if (!apple2_init(m)) {
        fail("init");
    }
    m->nsc.now_fn = fixed_now;
    apple2_set_noslot_clock(m, present);
}

static void test_read_set_snapshot(void)
{
    apple2_t m;
    apple2_t loaded;
    uint8_t got[8];
    uint8_t written[8];
    uint8_t *blob;
    size_t size;
    size_t wrote;
    uint64_t mask_after;
    apple2_nsc_civil set_to;

    fill_now(13, 45, 7);
    boot(&m, true);

    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    expect_true("data phase", m.nsc.clock_register);
    nsc_read_bytes(&m, 0xC304, got);
    expect_clock("host latch", &g_now, got);

    /* Mismatch locks the matcher until A2=1. */
    nsc_arm_reset(&m, 0xC300);
    (void)lda_abs(&m, 0xC300); /* pattern LSB is 1 */
    nsc_pattern(&m, 0xC300);
    expect_true("mismatch did not open the clock", !m.nsc.clock_register);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_read_bytes(&m, 0xC304, got);
    expect_clock("after rearm", &g_now, got);

    /* Debugger reads do not move the matcher. */
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern_from(&m, 0xC300, 0, 8);
    mask_after = m.nsc.compare_mask;
    expect_true("partial pattern advanced", mask_after != 1u);
    (void)apple2_debug_read(&m, 0xC300);
    (void)apple2_debug_read(&m, 0xC301);
    (void)apple2_debug_read(&m, 0xC304);
    (void)apple2_debug_read(&m, 0xD000);
    expect_u64("debug peek", mask_after, m.nsc.compare_mask);
    nsc_pattern_from(&m, 0xC300, 8, 56);
    nsc_read_bytes(&m, 0xC304, got);
    expect_clock("after debug peek", &g_now, got);

    /* Set time: 18:05:09 same day. Hundredths stay with the injected clock. */
    set_to = g_now;
    set_to.hour = 18;
    set_to.minute = 5;
    set_to.second = 9;
    written[0] = to_bcd(g_now.centisecond);
    written[1] = to_bcd(set_to.second);
    written[2] = to_bcd(set_to.minute);
    written[3] = to_bcd(set_to.hour);
    written[4] = to_bcd(set_to.wday + 1);
    written[5] = to_bcd(set_to.day);
    written[6] = to_bcd(set_to.month);
    written[7] = to_bcd(set_to.year % 100);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_write_bytes(&m, 0xC300, written);
    expect_true("write finished", !m.nsc.clock_register);
    expect_true("offset stored", m.nsc.offset_seconds != 0);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_read_bytes(&m, 0xC304, got);
    expect_clock("set time", &set_to, got);

    /* $C800 answers after slot 3 has selected the internal overlay. */
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC800);
    nsc_read_bytes(&m, 0xC804, got);
    expect_clock("C800", &set_to, got);

    /* Slot ROM and language-card RAM are not the CD socket. */
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC600);
    expect_true("slot ROM ignored", !m.nsc.clock_register && m.nsc.compare_mask == 1u);
    softswitch_language_card(&m, 0xC083, 0);
    softswitch_language_card(&m, 0xC083, 0);
    expect_true("LC read", (apple2_state_flags(&m) & A2S_LC_READ) != 0);
    nsc_pattern(&m, 0xD000);
    expect_true("LC RAM ignored", !m.nsc.clock_register && m.nsc.compare_mask == 1u);
    softswitch_language_card(&m, 0xC081, 0);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_read_bytes(&m, 0xC304, got);
    expect_clock("still set", &set_to, got);

    size = apple2_snapshot_size(&m);
    blob = (uint8_t *)malloc(size);
    if (blob == NULL) {
        fail("malloc");
    }
    wrote = apple2_snapshot_save(&m, blob, size);
    expect_true("save", wrote == size);

    if (!apple2_init(&loaded)) {
        fail("load init");
    }
    loaded.nsc.now_fn = fixed_now;
    expect_true("load", apple2_snapshot_load(&loaded, blob, wrote));
    expect_true("snapshot present", loaded.nsc.present);
    expect_true("snapshot offset", loaded.nsc.offset_seconds == m.nsc.offset_seconds);
    nsc_arm_reset(&loaded, 0xC300);
    nsc_pattern(&loaded, 0xC300);
    nsc_read_bytes(&loaded, 0xC304, got);
    expect_clock("snapshot time", &set_to, got);

    /* Drop NSCK: presence stays, offset and matcher return to idle. */
    {
        size_t pos = 32;
        int found = 0;
        while (pos + 8 <= wrote) {
            uint32_t tag = (uint32_t)blob[pos] |
                ((uint32_t)blob[pos + 1] << 8) |
                ((uint32_t)blob[pos + 2] << 16) |
                ((uint32_t)blob[pos + 3] << 24);
            uint32_t clen = (uint32_t)blob[pos + 4] |
                ((uint32_t)blob[pos + 5] << 8) |
                ((uint32_t)blob[pos + 6] << 16) |
                ((uint32_t)blob[pos + 7] << 24);
            if (tag == 0x4B43534Eu) { /* 'NSCK' LE */
                memmove(blob + pos, blob + pos + 8 + clen, wrote - (pos + 8 + clen));
                wrote -= (size_t)(8u + clen);
                found = 1;
                break;
            }
            if (clen > wrote || pos + 8 + clen > wrote) {
                fail("chunk walk");
            }
            pos += 8u + clen;
        }
        expect_true("found NSCK", found);
    }
    expect_true("load without NSCK", apple2_snapshot_load(&loaded, blob, wrote));
    expect_true("presence kept", loaded.nsc.present);
    expect_true("offset cleared", loaded.nsc.offset_seconds == 0);
    expect_u64("matcher idle", 1u, loaded.nsc.compare_mask);
    nsc_arm_reset(&loaded, 0xC300);
    nsc_pattern(&loaded, 0xC300);
    nsc_read_bytes(&loaded, 0xC304, got);
    expect_clock("back to host", &g_now, got);

    free(blob);
    apple2_shutdown(&loaded);
    apple2_shutdown(&m);
}

static void test_absent_and_iiplus(void)
{
    apple2_t m;
    uint8_t got[8];
    uint8_t rom_bit;
    int i;

    fill_now(13, 45, 7);
    boot(&m, false);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_read_bytes(&m, 0xC304, got);
    rom_bit = (uint8_t)(apple2_debug_read(&m, 0xC304) & 1u);
    for (i = 0; i < 8; ++i) {
        expect_u8("disabled is ROM D0", rom_bit ? 0xFFu : 0x00u, got[i]);
    }
    expect_true("disabled not latched", !m.nsc.clock_register);

    apple2_set_noslot_clock(&m, true);
    apple2_set_model(&m, APPLE2_MODEL_II_PLUS);
    nsc_arm_reset(&m, 0xC300);
    nsc_pattern(&m, 0xC300);
    nsc_read_bytes(&m, 0xC304, got);
    rom_bit = (uint8_t)(apple2_debug_read(&m, 0xC304) & 1u);
    for (i = 0; i < 8; ++i) {
        expect_u8("][+ has no CD socket", rom_bit ? 0xFFu : 0x00u, got[i]);
    }
    expect_true("][+ present flag kept", m.nsc.present);

    apple2_shutdown(&m);
}

int main(void)
{
    test_read_set_snapshot();
    test_absent_and_iiplus();
    printf("ok\n");
    return 0;
}
