#include "boot.h"
#undef NDEBUG
#include <assert.h>
#include <stddef.h>

static void expect(Attempt a, unsigned run, unsigned changed, unsigned missing, unsigned failed)
{
    Issues i;
    assert(evaluate(a, &i));
    assert(i.execution == run && i.changed == changed);
    assert(i.missing == missing && i.new_failures == failed);
}

int main(void)
{
    Attempt a = restored;
    expect(a, 0, 0, 0, 0);
    a.transfer_complete = false;
    a.trial_source = UNKNOWN_SOURCE;
    a.trial_kernel = UNKNOWN_KERNEL;
    expect(a, TRANSFER | SOURCE | KERNEL, 0, 0, 0);
    a.transfer_complete = true;
    a.trial_source = INSTALLED;
    a.trial_kernel = PLAIN;
    expect(a, SOURCE | KERNEL, 0, 0, 0);

    a = restored;
    a.after.running = CAPTURE;
    expect(a, 0, 0, DISPLAY, 0);
    a = restored;
    a.after.loader = "plum";
    expect(a, 0, CHANGED_DIGESTS, 0, 0);
    a = restored;
    a.after.running |= PREVIEW;
    a.after.failed = 0;
    expect(a, 0, 0, 0, 0);
    a = restored;
    a.after.failed |= PREVIEW;
    expect(a, 0, 0, 0, PREVIEW);
    a.trial_source = a.after.source = UNKNOWN_SOURCE;
    expect(a, SOURCE, CHANGED_SOURCE, 0, PREVIEW);
    a.trial_kernel = a.after.kernel = UNKNOWN_KERNEL;
    expect(a, SOURCE | KERNEL, CHANGED_SOURCE | CHANGED_KERNEL, 0, PREVIEW);

    Issues i;
    a = restored;
    a.before.loader = NULL;
    assert(!evaluate(a, &i));
    a = restored;
    a.before.image = "";
    assert(!evaluate(a, &i));
    a = restored;
    a.before.running |= 16u;
    assert(!evaluate(a, &i));
    a = restored;
    a.after.failed |= 16u;
    assert(!evaluate(a, &i));
    return 0;
}
