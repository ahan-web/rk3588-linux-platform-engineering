#include "retry.h"
#include <stdio.h>
#include <string.h>

const Record normal = {
    .target_ok = true, .bundle_ok = true,
    .requested = {[VIEW] = 1, [CLOCK] = 1},
    .before = {{MISSING, INSTALLED}, 1u << BASE},
    .runs = {
        {{1, 0}, {{INSTALLED, INSTALLED}, 1u << BASE}},
        {{0, 0}, {{INSTALLED, INSTALLED}, 1u << BASE}}
    },
    .synchronized = true, .server_selected = true, .explicit_save = true
};

const char *check_install(const Record *r, Audit *audit)
{
    *audit = (Audit){.incomplete = PACKAGES};
    if (!r->target_ok)
        return "wrong installation target";
    if (!r->bundle_ok)
        return "bundle verification failed";

    size_t requested = 0;
    for (int p = 0; p < PACKAGES; ++p) {
        if (r->requested[p] > 1)
            return "duplicate request";
        requested += r->requested[p];
    }
    if (!requested)
        return "empty request";

    const Inventory *before = &r->before;
    for (unsigned step = 0; step < 2; ++step) {
        const Run *run = &r->runs[step];
        for (int p = 0; p < PACKAGES; ++p) {
            bool wanted = r->requested[p] != 0;
            if ((before->state[p] != UNLISTED) != wanted ||
                (run->result.state[p] != UNLISTED) != wanted)
                return "incomplete or unexpected package list";
        }
        for (int p = 0; p < PACKAGES; ++p) {
            if (r->requested[p] && before->state[p] != MISSING && before->state[p] != INSTALLED)
                return "unresolved initial state";
        }
        size_t count = 0;
        for (int p = 0; p < PACKAGES; ++p) {
            unsigned needed = before->state[p] == MISSING;
            if (run->actions[p] != needed)
                return "actions differ from missing packages";
            count += needed;
        }
        for (int p = 0; p < PACKAGES; ++p) {
            if (r->requested[p] && run->result.state[p] != INSTALLED) {
                audit->incomplete = (enum Package)p;
                return "package incomplete";
            }
        }
        if (run->result.holds != r->before.holds)
            return "package holds changed";
        audit->counts[step] = count;
        ++audit->completed;
        before = &run->result;
    }
    if (!r->synchronized || !r->server_selected)
        return r->explicit_save ? "unsafe explicit save" : "clock pending, save deferred";
    return r->explicit_save ? NULL : "explicit save missing";
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Record r = normal;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        r.runs[1].actions[VIEW] = 1;
    else if (argc != 1)
        return 2;

    Audit a;
    const char *error = check_install(&r, &a);
    if (a.completed == 2)
        printf("packages complete, first=%zu, retry=%zu\n", a.counts[0], a.counts[1]);
    if (error) {
        if (a.completed < 2 && r.target_ok && r.bundle_ok)
            fprintf(stderr, "%s: ", a.completed ? "retry" : "first run");
        if (a.incomplete != PACKAGES) {
            const char *names[] = {"sample-view", "sample-clock", "sample-base"};
            fprintf(stderr, "%s ", names[a.incomplete]);
        }
        fprintf(stderr, "%s\n", error);
        return 1;
    }
    puts("synchronized save recorded");
    return 0;
}
#endif
