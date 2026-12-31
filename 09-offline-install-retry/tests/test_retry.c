#include "retry.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static int matches(const char *error, const char *expected)
{
    return error && !strcmp(error, expected);
}

static void reject(Record r, unsigned completed, const char *reason)
{
    Audit a;
    assert(matches(check_install(&r, &a), reason));
    assert(a.completed == completed);
    if (completed)
        assert(a.counts[0] == 1);
    if (completed == 2)
        assert(a.counts[1] == 0);
}

int main(void)
{
    Audit a;
    assert(!check_install(&normal, &a));
    assert(a.completed == 2 && a.counts[0] == 1 && a.counts[1] == 0);
    Record r = normal;
    r.before.state[VIEW] = INSTALLED;
    r.runs[0].actions[VIEW] = 0;
    assert(!check_install(&r, &a) && !a.counts[0] && !a.counts[1]);
    reject((Record){.target_ok = true}, 0, "bundle verification failed");
    reject((Record){0}, 0, "wrong installation target");

    r = normal;
    r.runs[0].result.state[VIEW] = PARTIAL;
    assert(matches(check_install(&r, &a), "package incomplete"));
    assert(!a.completed && a.incomplete == VIEW);
    r = normal;
    r.runs[1].actions[VIEW] = 1;
    reject(r, 1, "actions differ from missing packages");
    r = normal;
    r.runs[0].actions[VIEW] = 2;
    reject(r, 0, "actions differ from missing packages");
    r = normal;
    r.runs[0].actions[BASE] = 1;
    reject(r, 0, "actions differ from missing packages");
    r = normal;
    r.before.state[VIEW] = PARTIAL;
    reject(r, 0, "unresolved initial state");
    r = normal;
    r.requested[VIEW] = 2;
    reject(r, 0, "duplicate request");
    r = normal;
    r.runs[1].result.state[CLOCK] = UNLISTED;
    reject(r, 1, "incomplete or unexpected package list");
    for (unsigned i = 0; i < 2; ++i) {
        r = normal;
        r.runs[i].result.holds = 0;
        reject(r, i, "package holds changed");
    }
    r = normal;
    r.explicit_save = false;
    reject(r, 2, "explicit save missing");
    r.server_selected = false;
    reject(r, 2, "clock pending, save deferred");
    r.explicit_save = true;
    reject(r, 2, "unsafe explicit save");
    r.explicit_save = false;
    r.synchronized = false;
    reject(r, 2, "clock pending, save deferred");
    r.explicit_save = true;
    reject(r, 2, "unsafe explicit save");
    r.server_selected = true;
    reject(r, 2, "unsafe explicit save");
    return 0;
}
