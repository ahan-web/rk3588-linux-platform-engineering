#include "recovery.h"
#include <stdio.h>
#include <string.h>

static const enum Event cleanup[] = {LOCK, RESTORE, UNLOCK};
const Record renewal = {
    .installed = true, .job = "setup", .target = RADIO,
    .journal = {"setup", RADIO, false},
    .history = cleanup, .events = 3,
    .before = {{DYNAMIC, "old", NULL}, {FIXED, NULL, "preserved"}},
    .after = {{DYNAMIC, "new", NULL}, {FIXED, NULL, "preserved"}}
};

static bool equal(const char *a, const char *b)
{
    return a && b ? strcmp(a, b) == 0 : a == b;
}

static const char *host_error(const Record *r)
{
    if (!r->job || !*r->job || !equal(r->journal.owner, r->job) ||
        r->journal.adapter != r->target)
        return "blocked: foreign recovery record";
    if (r->journal.active)
        return "blocked: owner still active";
    if (!r->history || r->events != 3 || r->history[0] != LOCK ||
        r->history[1] != RESTORE || r->history[2] != UNLOCK)
        return "unverified: expected one locked restore";

    if ((unsigned)r->target >= ADAPTERS || r->before[r->target].policy == ABSENT)
        return "failed: adapter inventory changed";
    for (size_t i = 0; i < ADAPTERS; ++i) {
        if ((r->before[i].policy == ABSENT) != (r->after[i].policy == ABSENT))
            return "failed: adapter inventory changed";
    }
    if (r->temporary_left)
        return "failed: temporary setting remains";
    for (size_t i = 0; i < ADAPTERS; ++i) {
        Settings b = r->before[i], a = r->after[i];
        if (i == (size_t)r->target || b.policy == ABSENT)
            continue;
        if (a.policy != b.policy || !equal(a.lease, b.lease) || !equal(a.profile, b.profile))
            return "failed: unrelated adapter changed";
    }
    Settings current = r->after[r->target];
    if (r->before[r->target].policy != DYNAMIC || current.policy != DYNAMIC)
        return "failed: expected dynamic policy";
    if (!current.lease || !current.lease[strspn(current.lease, " \t\r\n\v\f")])
        return "failed: no lease";
    return NULL;
}

Verdict check_recovery(const Record *r)
{
    return (Verdict){r->installed, host_error(r)};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Record r = renewal;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        r.temporary_left = true;
    else if (argc != 1)
        return 2;

    Verdict v = check_recovery(&r);
    bool failed = !v.installed || v.host_error;
    FILE *stream = failed ? stderr : stdout;
    fprintf(stream, "device=%s, host=%s", v.installed ? "complete" : "failed",
            v.host_error ? v.host_error : "restored");
    if (!v.host_error)
        fprintf(stream, ", lease=%s", r.after[r.target].lease);
    fputc('\n', stream);
    return failed;
}
#endif
