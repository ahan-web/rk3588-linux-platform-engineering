#include "matrix.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

const enum Card cards[2] = {AMBER, BLUE};
const Row matrix[8] = {
    {AMBER, WIDE,   LOWER,  {OK, CRC},           TRANSFER_FAILED},
    {AMBER, WIDE,   HIGHER, {OK, CRC},           TRANSFER_FAILED},
    {AMBER, NARROW, LOWER,  {OK, OK, OK, MATCH}, PASSED},
    {AMBER, NARROW, HIGHER, {NONE},              UNTESTED},
    {BLUE,  WIDE,   LOWER,  {OK, CRC},           TRANSFER_FAILED},
    {BLUE,  WIDE,   HIGHER, {OK, CRC},           TRANSFER_FAILED},
    {BLUE,  NARROW, LOWER,  {OK, OK, OK, MATCH}, PASSED},
    {BLUE,  NARROW, HIGHER, {NONE},              UNTESTED}
};

static const char *classify(const Row *row, Report *out)
{
    const enum Observation success[] = {OK, OK, OK, MATCH};
    const enum Observation failure[] = {FAILED, CRC, FAILED, MISMATCH};
    out->evidence = PASSED;
    for (int i = 0; i < STAGES; ++i) {
        enum Observation v = row->stage[i];
        out->stage = (enum Stage)i;
        if (out->evidence != PASSED) {
            if (v != NONE)
                return "recorded after stop";
        } else if (v == NONE) {
            out->evidence = i == COMMAND ? UNTESTED : INCOMPLETE;
        } else if (v == failure[i]) {
            out->evidence = TRANSFER_FAILED;
        } else if (v != success[i]) {
            return "invalid outcome";
        }
    }
    out->stage = STAGES;
    return row->claim == out->evidence ? NULL : "claim mismatch";
}

const char *check_matrix(const enum Card *list, size_t n, const Row *rows, size_t len,
                         Report *out)
{
    bool included[CARDS] = {false};
    bool seen[CARDS][2][2] = {{{false}}};
    *out = (Report){.stage = STAGES, .row = len};
    if (!n || n > CARDS || !list || (len && !rows))
        return "invalid matrix input";
    for (size_t i = 0; i < n; ++i) {
        if ((unsigned)list[i] >= CARDS || included[list[i]])
            return "invalid or duplicate card";
        included[list[i]] = true;
    }
    for (size_t i = 0; i < len; ++i) {
        const Row *r = &rows[i];
        out->row = i;
        if ((unsigned)r->card >= CARDS || !included[r->card] ||
            (unsigned)r->width > NARROW || (unsigned)r->clock > HIGHER ||
            seen[r->card][r->width][r->clock])
            return "duplicate or unexpected cell";
        seen[r->card][r->width][r->clock] = true;
        const char *error = classify(r, out);
        if (error)
            return error;
        ++out->count[out->evidence];
    }
    /* Each accepted cell is unique and belongs to the requested product. */
    out->row = len;
    return len == n * 4 ? NULL : "missing cells";
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Row rows[8];
    memcpy(rows, matrix, sizeof rows);
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        rows[0].stage[WRITE] = OK;
    else if (argc != 1)
        return 2;
    Report r;
    const char *error = check_matrix(cards, 2, rows, 8, &r);
    if (error) {
        const char *stage[] = {"command", "read", "write", "hash"};
        if (r.row < 8)
            fprintf(stderr, "row %zu: ", r.row);
        if (r.stage != STAGES)
            fprintf(stderr, "%s ", stage[r.stage]);
        fprintf(stderr, "%s\n", error);
        return 1;
    }
    printf("consistent record: passed=%zu, failed=%zu, untested=%zu, incomplete=%zu\n",
           r.count[PASSED], r.count[TRANSFER_FAILED], r.count[UNTESTED], r.count[INCOMPLETE]);
    return 0;
}
#endif
