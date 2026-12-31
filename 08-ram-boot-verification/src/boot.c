#include "boot.h"
#include <stdio.h>
#include <string.h>

const Attempt restored = {
    {INSTALLED, PLAIN, "peach", "pear", CAPTURE | DISPLAY, DEMO},
    {INSTALLED, PLAIN, "peach", "pear", CAPTURE | DISPLAY, DEMO},
    true, RAM, INSTRUMENTED
};

bool evaluate(Attempt a, Issues *out)
{
    Snapshot b = a.before, r = a.after;
    const unsigned known = CAPTURE | DISPLAY | DEMO | PREVIEW;
    if ((b.running | b.failed | r.running | r.failed) & ~known)
        return false;
    if (b.source != INSTALLED || b.kernel != PLAIN ||
        !b.image || !*b.image || !b.loader || !*b.loader)
        return false;

    Issues issues = {0};
    if (!a.transfer_complete)
        issues.execution |= TRANSFER;
    if (a.trial_source != RAM)
        issues.execution |= SOURCE;
    if (a.trial_kernel != INSTRUMENTED)
        issues.execution |= KERNEL;

    if (r.source != b.source)
        issues.changed |= CHANGED_SOURCE;
    if (r.kernel != b.kernel)
        issues.changed |= CHANGED_KERNEL;
    if (!r.image || !r.loader || strcmp(b.image, r.image) || strcmp(b.loader, r.loader))
        issues.changed |= CHANGED_DIGESTS;
    issues.missing = b.running & ~r.running;
    issues.new_failures = r.failed & ~b.failed;
    *out = issues;
    return true;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Attempt a = restored;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        a.after.running &= ~(unsigned)DISPLAY;
    else if (argc != 1)
        return 2;

    Issues i;
    if (!evaluate(a, &i)) {
        fputs("invalid baseline or service mask\n", stderr);
        return 2;
    }
    if (!i.execution)
        puts("execution confirmed");
    if (i.execution & TRANSFER)
        puts("execution: transfer incomplete");
    if (i.execution & SOURCE)
        puts("execution: no RAM boot evidence");
    if (i.execution & KERNEL)
        puts("execution: test kernel unconfirmed");

    bool returned = !i.changed && !i.missing && !i.new_failures;
    if (returned)
        puts("return confirmed");
    if (i.changed & CHANGED_SOURCE)
        puts("return: changed source");
    if (i.changed & CHANGED_KERNEL)
        puts("return: changed kernel");
    if (i.changed & CHANGED_DIGESTS)
        puts("return: changed digests");
    const char *names[] = {"capture", "display", "demo", "preview"};
    for (size_t k = 0; k < sizeof names / sizeof names[0]; ++k) {
        if (i.missing & (1u << k))
            printf("return: missing service %s\n", names[k]);
        if (i.new_failures & (1u << k))
            printf("return: new failure %s\n", names[k]);
    }
    return i.execution || !returned;
}
#endif
