#include "compare_release.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void reject(Envelope base, Envelope control, Envelope candidate, const char *reason)
{
    bool changed = false;
    const char *error = compare_release(base, control, candidate, &changed);
    assert(error && !strcmp(error, reason) && !changed);
}

int main(void)
{
    Envelope base = example_base(), control = base, add = example_addition();
    control.time = "later";
    bool changed;
    assert(!compare_release(base, control, add, &changed) && changed);
    assert(!compare_release(base, base, add, &changed) && !changed);
    reject(base, add, add, "control changed the payload");
    reject(base, control, control, "only ruler=lime may be added");
    reject(add, add, add, "ruler already present");

    Envelope edit = add;
    edit.embedded.trailing_space = " ";
    reject(base, control, edit, "embedded payload differs from standalone");
    edit.standalone.trailing_space = " ";
    assert(!compare_release(base, control, edit, &changed));
    edit = add;
    edit.extra_fields = true;
    reject(base, control, edit, "unexpected envelope fields");
    edit = add;
    edit.standalone.extra_fields = edit.embedded.extra_fields = true;
    reject(base, control, edit, "unexpected manifest fields");
    edit = add;
    edit.standalone.held.count = edit.embedded.held.count = 0;
    reject(base, control, edit, "held list changed");
    edit = add;
    const char *const mixed[] = {"shared", "paper"};
    edit.standalone.overlays.items = edit.embedded.overlays.items = mixed;
    reject(base, control, edit, "overlay selection changed");

    const char *const reversed[] = {"tile", "shared"};
    edit.standalone.overlays.items = edit.embedded.overlays.items = reversed;
    reject(base, control, edit, "overlay selection changed");

    const Package swapped[] = {{"brush", "amber"}, {"canvas", "blue"}};
    Envelope reordered = control;
    reordered.embedded.packages = swapped;
    reject(base, reordered, add, "embedded payload differs from standalone");
    reordered.standalone.packages = swapped;
    reject(base, reordered, add, "control changed the payload");

    edit = add;
    Package packages[] = {{"canvas", "blue"}, {"brush", "red"}, {"ruler", "lime"}};
    edit.standalone.packages = edit.embedded.packages = packages;
    reject(base, control, edit, "only ruler=lime may be added");
    packages[1] = packages[2];
    packages[2] = (Package){"brush", "amber"};
    assert(!compare_release(base, control, edit, &changed));
    edit.standalone.count = edit.embedded.count = 2;
    reject(base, control, edit, "only ruler=lime may be added");
    puts("release tests passed");
    return 0;
}
