#ifndef RETRY_H
#define RETRY_H

#include <stdbool.h>
#include <stddef.h>

enum Package { VIEW, CLOCK, BASE, PACKAGES };
enum State { UNLISTED, MISSING, INSTALLED, PARTIAL };
typedef struct {
    enum State state[PACKAGES];
    unsigned holds; /* One bit per package. */
} Inventory;

typedef struct {
    unsigned actions[PACKAGES]; /* Multiplicity matters even when order does not. */
    Inventory result;
} Run;

typedef struct {
    bool target_ok, bundle_ok;
    unsigned requested[PACKAGES];
    Inventory before;
    Run runs[2];
    bool synchronized, server_selected, explicit_save;
} Record;

typedef struct {
    size_t counts[2];
    unsigned completed;
    enum Package incomplete;
} Audit;

extern const Record normal;
const char *check_install(const Record *r, Audit *audit);

#endif
