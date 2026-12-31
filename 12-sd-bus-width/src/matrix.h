#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

enum Card { AMBER, BLUE, CARDS };
enum Width { WIDE, NARROW };
enum Clock { LOWER, HIGHER };
enum Observation { NONE, OK, FAILED, CRC, MATCH, MISMATCH };
enum Result { PASSED, TRANSFER_FAILED, UNTESTED, INCOMPLETE };
enum Stage { COMMAND, READ, WRITE, HASH, STAGES };

typedef struct {
    enum Card card;
    enum Width width;
    enum Clock clock;
    enum Observation stage[STAGES];
    enum Result claim;
} Row;

typedef struct {
    size_t count[4];
    size_t row;
    enum Stage stage;
    enum Result evidence;
} Report;

extern const enum Card cards[2];
extern const Row matrix[8];
/* Use totals only after success. row == len means no row error.
   stage == STAGES means the diagnostic has no specific stage. */
const char *check_matrix(const enum Card *list, size_t n, const Row *rows, size_t len,
                         Report *out);

#endif
