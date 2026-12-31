#ifndef COMPARE_RELEASE_H
#define COMPARE_RELEASE_H

#include <stdbool.h>
#include <stddef.h>

typedef struct { const char *name, *label; } Package;
typedef struct { const char *const *items; size_t count; } Labels;
typedef struct {
    const Package *packages;
    size_t count;
    Labels held, overlays;
    const char *trailing_space;
    bool extra_fields;
} Payload;

typedef struct {
    Payload standalone, embedded;
    const char *time;
    bool extra_fields;  /* envelope or package header */
} Envelope;

/* Borrow arrays with unique package names and valid strings. On success
   return NULL and write whether the control time differs from the base. */
const char *compare_release(Envelope base, Envelope control, Envelope candidate,
                            bool *time_changed);
Envelope example_base(void);
Envelope example_addition(void);

#endif
