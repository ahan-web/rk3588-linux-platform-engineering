#include "matrix.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static int matches(const char *error, const char *expected)
{
    return error && !strcmp(error, expected);
}

int main(void)
{
    Report r;
    assert(!check_matrix(cards, 2, matrix, 8, &r));
    assert(r.count[PASSED] == 2 && r.count[TRANSFER_FAILED] == 4);
    assert(r.count[UNTESTED] == 2 && r.count[INCOMPLETE] == 0);
    assert(!check_matrix(cards, 1, matrix, 4, &r));
    assert(check_matrix(NULL, 0, NULL, 0, &r));
    assert(check_matrix((enum Card[]){BLUE, BLUE}, 2, matrix, 8, &r));
    assert(matches(check_matrix(cards, 2, matrix, 7, &r), "missing cells"));

    Row rows[8];
    memcpy(rows, matrix, sizeof rows);
    rows[0].stage[WRITE] = OK;
    assert(matches(check_matrix(cards, 2, rows, 8, &r), "recorded after stop"));
    assert(r.row == 0 && r.stage == WRITE);
    rows[0] = matrix[0];
    rows[3].claim = PASSED;
    assert(matches(check_matrix(cards, 2, rows, 8, &r), "claim mismatch"));
    assert(r.row == 3 && r.evidence == UNTESTED && r.stage == STAGES);
    rows[3] = matrix[3];
    rows[2].stage[HASH] = NONE;
    assert(check_matrix(cards, 2, rows, 8, &r) && r.evidence == INCOMPLETE);
    rows[2].claim = INCOMPLETE;
    assert(!check_matrix(cards, 2, rows, 8, &r) && r.count[INCOMPLETE] == 1);

    const enum Observation failures[][STAGES] = {
        {FAILED}, {OK, OK, FAILED}, {OK, OK, OK, MISMATCH}
    };
    rows[2] = matrix[2];
    for (size_t i = 0; i < 3; ++i) {
        memcpy(rows[2].stage, failures[i], sizeof rows[2].stage);
        assert(matches(check_matrix(cards, 2, rows, 8, &r), "claim mismatch"));
        assert(r.evidence == TRANSFER_FAILED);
    }
    rows[2] = matrix[2];
    rows[2].stage[READ] = FAILED;
    assert(matches(check_matrix(cards, 2, rows, 8, &r), "invalid outcome"));
    rows[2].stage[READ] = NONE;
    assert(matches(check_matrix(cards, 2, rows, 8, &r), "recorded after stop"));
    rows[2] = matrix[2];
    rows[7] = rows[0];
    assert(matches(check_matrix(cards, 2, rows, 8, &r), "duplicate or unexpected cell"));
    assert(r.row == 7 && r.stage == STAGES);
    rows[7].card = CARDS;
    assert(check_matrix(cards, 2, rows, 8, &r));
    return 0;
}
