#ifndef PROPERTIES_H
#define PROPERTIES_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *name;
    const int32_t *values;
    size_t length;
} Property;

typedef struct {
    const char *name;
    int32_t first;
} Pair;

typedef struct {
    const Property *properties;
    size_t count;
    const Pair *expected;
    size_t expected_count;
    const char *expected_package, *installed_package;
} Record;

extern const Record mixed;
/* Supply a separate buffer of capacity pairs. The written prefix borrows names
   from the input. Values are copied. NULL return means both checks passed. */
const char *check_properties(const Record *r, Pair *out, size_t capacity, size_t *written);

#endif
