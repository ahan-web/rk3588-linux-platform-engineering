#ifndef INTERVALS_H
#define INTERVALS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int64_t seq, start, end, valid, transition, a, b;
} Sample;

typedef struct {
    uint64_t a, b, covered, span;
    size_t repeats, transitions, empty;
} Totals;

/* Borrow n rows. Set *out only on success (NULL error). */
const char *summarize(const Sample *rows, size_t n, Totals *out);
extern const Sample trace[5];

#endif
