#include "recovery.h"
#undef NDEBUG
#include <assert.h>
#include <string.h>

static void expect(Record r, const char *error)
{
    Verdict v = check_recovery(&r);
    assert(v.installed == r.installed);
    if (error)
        assert(v.host_error && !strcmp(v.host_error, error));
    else
        assert(!v.host_error);
}

int main(void)
{
    Record r = renewal;
    expect(r, NULL);
    r.before[RADIO].lease = NULL;
    expect(r, NULL);
    r.before[RADIO].lease = "new";
    expect(r, NULL);
    r = renewal;
    r.installed = false;
    expect(r, NULL);

    r = renewal;
    r.temporary_left = true;
    expect(r, "failed: temporary setting remains");
    r = renewal;
    r.after[RADIO] = (Settings){FIXED, "old", NULL};
    expect(r, "failed: expected dynamic policy");
    r = renewal;
    r.after[CABLE] = (Settings){DYNAMIC, "extra", NULL};
    expect(r, "failed: unrelated adapter changed");
    r = renewal;
    r.after[CABLE].lease = "extra";
    expect(r, "failed: unrelated adapter changed");
    r = renewal;
    r.after[CABLE].profile = "changed";
    expect(r, "failed: unrelated adapter changed");
    r.after[CABLE].policy = ABSENT;
    expect(r, "failed: adapter inventory changed");
    r = renewal;
    r.after[RADIO].lease = " \t\n";
    expect(r, "failed: no lease");
    r.after[RADIO].lease = NULL;
    expect(r, "failed: no lease");

    r = renewal;
    r.journal.active = true;
    r.history = NULL;
    r.events = 0;
    expect(r, "blocked: owner still active");
    r.journal.owner = "other";
    expect(r, "blocked: foreign recovery record");
    r = renewal;
    r.journal.adapter = CABLE;
    expect(r, "blocked: foreign recovery record");
    r = renewal;
    r.history = (enum Event[]){LOCK, RESTORE, RESTORE, UNLOCK};
    r.events = 4;
    expect(r, "unverified: expected one locked restore");
    r.events = 3;
    expect(r, "unverified: expected one locked restore");
    r = renewal;
    r.target = r.journal.adapter = ADAPTERS;
    expect(r, "failed: adapter inventory changed");
    return 0;
}
