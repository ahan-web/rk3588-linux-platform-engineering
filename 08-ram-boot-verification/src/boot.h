#ifndef BOOT_H
#define BOOT_H

#include <stdbool.h>

enum Source { UNKNOWN_SOURCE, INSTALLED, RAM };
enum Kernel { UNKNOWN_KERNEL, PLAIN, INSTRUMENTED };
enum Service { CAPTURE = 1, DISPLAY = 2, DEMO = 4, PREVIEW = 8 };

typedef struct {
    enum Source source;
    enum Kernel kernel;
    const char *image, *loader; /* Borrowed digest labels. */
    unsigned running, failed;
} Snapshot;

typedef struct {
    Snapshot before, after;
    bool transfer_complete;
    enum Source trial_source;
    enum Kernel trial_kernel;
} Attempt;

enum Execution { TRANSFER = 1, SOURCE = 2, KERNEL = 4 };
enum Return { CHANGED_SOURCE = 1, CHANGED_KERNEL = 2, CHANGED_DIGESTS = 4 };
typedef struct {
    unsigned execution, changed, missing, new_failures;
} Issues;

extern const Attempt restored;
/* False means an invalid baseline or unsupported service mask. */
bool evaluate(Attempt a, Issues *out);

#endif
