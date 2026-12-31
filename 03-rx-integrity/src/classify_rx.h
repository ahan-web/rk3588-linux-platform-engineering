#ifndef CLASSIFY_RX_H
#define CLASSIFY_RX_H

#include <stdio.h>

typedef struct {
    const char *sample, *nic, *recheck, *original_to_copy, *copy_to_later, *retry;
} Observation;

enum {
    NO_NIC = 1, NO_RECHECK = 2, MISMATCH = 4, BOTH_BAD = 8,
    COPY_CHANGED = 16, COPY_UNKNOWN = 32, LATER_CHANGED = 64, LATER_UNKNOWN = 128,
    RETRY_UNKNOWN = 256, RETRY_FAILED = 512, EMPTY = 1024
};

/* Rows are borrowed. The sample label is optional and only used for display.
   A NULL verdict, comparison or retry means missing evidence. */
unsigned classify_rx(const Observation *rows, size_t count, FILE *log);

#endif
