#ifndef RECOVERY_H
#define RECOVERY_H

#include <stdbool.h>
#include <stddef.h>

enum Adapter { RADIO, CABLE, ADAPTERS };
enum Policy { ABSENT, DYNAMIC, FIXED };
enum Event { LOCK, RESTORE, UNLOCK };

typedef struct {
    enum Policy policy;
    const char *lease, *profile;
} Settings;

/* Strings and the event list are borrowed for the duration of the check. */
typedef struct {
    bool installed;
    const char *job;
    enum Adapter target;
    struct {
        const char *owner;
        enum Adapter adapter;
        bool active;
    } journal;
    const enum Event *history;
    size_t events;
    Settings before[ADAPTERS], after[ADAPTERS];
    bool temporary_left;
} Record;

typedef struct {
    bool installed;
    const char *host_error; /* NULL means restored. */
} Verdict;

extern const Record renewal;
Verdict check_recovery(const Record *r);

#endif
