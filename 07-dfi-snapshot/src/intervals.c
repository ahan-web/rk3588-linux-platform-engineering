#include "intervals.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

const Sample trace[5] = {
    /* seq, start, end, valid ticks, transition, raw A, raw B */
    {1,  0, 10, 10, 0,  9,  2},
    {1,  0, 10, 10, 0,  9,  2},
    {2, 10, 20, 10, 1, 40, 50},
    {3, 20, 30,  0, 0,  7,  8},
    {5, 40, 50,  5, 0,  3,  4}
};

const char *summarize(const Sample *rows, size_t n, Totals *out)
{
    Totals t = {0};
    for (size_t i = 0; i < n; ++i) {
        Sample s = rows[i];
        if (s.seq < 0 || s.start < 0 || s.end <= s.start ||
            s.valid < 0 || s.valid > s.end - s.start ||
            s.transition < 0 || s.transition > 1 || s.a < 0 || s.b < 0)
            return "invalid interval or counter";

        if (i) {
            Sample p = rows[i - 1];
            if (s.seq == p.seq) {
                if (s.start != p.start || s.end != p.end || s.valid != p.valid ||
                    s.transition != p.transition || s.a != p.a || s.b != p.b)
                    return "conflicting reread";
                ++t.repeats;
                continue;
            }
            if (s.seq < p.seq || s.start < p.end)
                return "out of order or overlapping intervals";
            if (s.seq - p.seq > 1 && s.start == p.end)
                return "missing sequence without a time gap";
        }
        if (s.transition) {
            ++t.transitions;
        } else if (!s.valid) {
            ++t.empty;
        } else {
            if ((uint64_t)s.a > UINT64_MAX - t.a || (uint64_t)s.b > UINT64_MAX - t.b)
                return "raw count overflow";
            /* Disjoint valid ticks fit inside the elapsed span. */
            t.covered += (uint64_t)s.valid;
            t.a += (uint64_t)s.a;
            t.b += (uint64_t)s.b;
        }
    }
    if (!t.covered)
        return "no valid observation";
    t.span = (uint64_t)(rows[n - 1].end - rows[0].start);
    *out = t;
    return NULL;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Sample rows[5];
    memcpy(rows, trace, sizeof rows);
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        rows[1].a = 8;
    else if (argc != 1)
        return 2;

    Totals t;
    const char *error = summarize(rows, 5, &t);
    if (error) {
        fprintf(stderr, "%s\n", error);
        return 1;
    }
    printf("raw A=%" PRIu64 " B=%" PRIu64 " coverage=%" PRIu64 "/%" PRIu64
           " (%.1f%%) unknown=%" PRIu64 " repeats=%zu transitions=%zu zero=%zu\n",
           t.a, t.b, t.covered, t.span, 100.0 * t.covered / t.span,
           t.span - t.covered, t.repeats, t.transitions, t.empty);
    return 0;
}
#endif
