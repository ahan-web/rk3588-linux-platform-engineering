#ifndef CHECK_MAP_H
#define CHECK_MAP_H

#include <stdint.h>
#include <stdio.h>

typedef struct { int64_t start, end; } Span;
typedef struct { const Span *spans; size_t count; } Map;

enum {
    INVALID_MAP = 1, OUTSIDE_DECLARED = 2, OUTSIDE_ACCESSIBLE = 4,
    PHANTOM = 8, EXCLUDED = 16
};

/* Borrow three arrays for this call. Pass NULL for a silent check. */
unsigned check_map(Map declared, Map accessible, Map requests, FILE *log);

#endif
