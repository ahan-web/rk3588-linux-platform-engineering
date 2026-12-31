#include "properties.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static const int32_t tone[] = {0}, scale[] = {2, 3};
static const Property properties[] = {
    {"tone", tone, 1}, {"hint", NULL, 0}, {"scale", scale, 2}
};
static const Pair expected[] = {{"tone", 0}, {"scale", 2}};
const Record mixed = {properties, 3, expected, 2, "guarded", "guarded"};

const char *check_properties(const Record *r, Pair *out, size_t capacity, size_t *written)
{
    *written = 0;
    if ((r->count && !r->properties) || (r->expected_count && !r->expected))
        return "missing array";
    for (size_t i = 0; i < r->count; ++i) {
        Property p = r->properties[i];
        if (!p.values || !p.length)
            continue;
        if (!out || *written == capacity)
            return "output buffer full";
        if (!p.name)
            return "missing property name";
        out[*written] = (Pair){p.name, p.values[0]};
        ++*written;
    }

    if (*written != r->expected_count)
        return "output mismatch";
    for (size_t i = 0; i < *written; ++i) {
        Pair target = r->expected[i];
        if (!target.name || strcmp(out[i].name, target.name) || out[i].first != target.first)
            return "output mismatch";
    }
    if (!r->expected_package || !*r->expected_package || !r->installed_package ||
        strcmp(r->expected_package, r->installed_package))
        return "package mismatch";
    return NULL;
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    Record r = mixed;
    if (argc == 2 && !strcmp(argv[1], "--fault"))
        r.installed_package = "baseline";
    else if (argc != 1)
        return 2;

    Pair pairs[2];
    size_t used;
    const char *error = check_properties(&r, pairs, 2, &used);
    FILE *stream = error ? stderr : stdout;
    for (size_t i = 0; i < used; ++i)
        fprintf(stream, "%s=%" PRId32 " ", pairs[i].name, pairs[i].first);
    if (error) {
        fprintf(stderr, "%s (expected %s, installed %s)\n", error,
                r.expected_package, r.installed_package);
        return 1;
    }
    printf("skipped=%zu package=%s\n", r.count - used, r.installed_package);
    return 0;
}
#endif
