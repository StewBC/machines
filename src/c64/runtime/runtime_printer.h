#pragma once

#include <stdbool.h>
#include <stdint.h>

struct runtime;

/* Soft-attach MPS-803-class printer on the machine. output_dir may be NULL/empty
   when disabling. Enabling with an empty dir fails soft (log + leave prior).
   The directory is created on the first host page write, not at enable.
   Format is fixed BMP for v1. device (4 or 5) is applied even when disabling. */
bool runtime_printer_set_enabled(
    struct runtime *rt,
    bool enabled,
    const char *output_dir,
    uint8_t device);

void runtime_printer_force_flush(struct runtime *rt);
