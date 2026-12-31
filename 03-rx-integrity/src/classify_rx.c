#include "classify_rx.h"
#include <string.h>

static int is(const char *field, const char *value)
{
    return field && !strcmp(field, value);
}

static unsigned classify(Observation row)
{
    unsigned issues = 0;
    if (!is(row.nic, "good") && !is(row.nic, "bad"))
        issues |= NO_NIC;
    if (!is(row.recheck, "good") && !is(row.recheck, "bad"))
        issues |= NO_RECHECK;
    if (!issues) {
        if (!is(row.nic, row.recheck))
            issues |= MISMATCH;
        else if (is(row.nic, "bad"))
            issues |= BOTH_BAD;
    }

    if (!is(row.original_to_copy, "same"))
        issues |= is(row.original_to_copy, "different") ? COPY_CHANGED : COPY_UNKNOWN;
    if (!is(row.copy_to_later, "same"))
        issues |= is(row.copy_to_later, "different") ? LATER_CHANGED : LATER_UNKNOWN;
    if (is(row.retry, "failed"))
        issues |= RETRY_FAILED;
    else if (!is(row.retry, "none") && !is(row.retry, "recovered"))
        issues |= RETRY_UNKNOWN;
    return issues;
}

static void report(FILE *out, Observation row, unsigned issues)
{
    fprintf(out, "%s: ", row.sample ? row.sample : "?");
    if (!issues)
        fputs("checks good and bytes unchanged | ", out);
    if (issues & NO_NIC)
        fputs("insufficient evidence: nic | ", out);
    if (issues & NO_RECHECK)
        fputs("insufficient evidence: recheck | ", out);
    if (issues & MISMATCH)
        fprintf(out, "verdict mismatch: NIC %s, recheck %s | ", row.nic, row.recheck);
    if (issues & BOTH_BAD)
        fputs("both checks reported bad | ", out);
    if (issues & COPY_CHANGED)
        fputs("bytes changed: original_to_copy | ", out);
    if (issues & COPY_UNKNOWN)
        fputs("insufficient evidence: original_to_copy | ", out);
    if (issues & LATER_CHANGED)
        fputs("bytes changed: copy_to_later | ", out);
    if (issues & LATER_UNKNOWN)
        fputs("insufficient evidence: copy_to_later | ", out);
    if (issues & RETRY_UNKNOWN)
        fputs("insufficient evidence: retry | ", out);
    if (issues & RETRY_FAILED)
        fputs("retry failed | ", out);
    fprintf(out, "retry=%s\n", row.retry ? row.retry : "?");
}

unsigned classify_rx(const Observation *rows, size_t count, FILE *log)
{
    if (!count || !rows) {
        if (log)
            fputs("no observations\n", log);
        return EMPTY;
    }
    unsigned all = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned issues = classify(rows[i]);
        if (log)
            report(log, rows[i], issues);
        all |= issues;
    }
    return all;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    const Observation clean = {"alpha", "good", "good", "same", "same", "none"};
    const Observation recovered = {"beta", "good", "bad", "same", "same", "recovered"};
    return classify_rx(argc == 2 ? &recovered : &clean, 1, stdout) != 0;
}
#endif
