#include "compare_release.h"
#include <stdio.h>
#include <string.h>

static bool same_labels(Labels a, Labels b)
{
    if (a.count != b.count)
        return false;
    for (size_t i = 0; i < a.count; ++i)
        if (strcmp(a.items[i], b.items[i]))
            return false;
    return true;
}

/* Tokenized compact text. Key order and the final whitespace are significant
   during packaging, even though they do not change the decoded policy. */
static bool same_payload(Payload a, Payload b)
{
    if (a.count != b.count || a.extra_fields != b.extra_fields ||
        strcmp(a.trailing_space, b.trailing_space) ||
        !same_labels(a.held, b.held) || !same_labels(a.overlays, b.overlays))
        return false;
    for (size_t i = 0; i < a.count; ++i) {
        if (strcmp(a.packages[i].name, b.packages[i].name) ||
            strcmp(a.packages[i].label, b.packages[i].label))
            return false;
    }
    return true;
}

static const char *unpack(Envelope item)
{
    if (item.extra_fields)
        return "unexpected envelope fields";
    if (!same_payload(item.standalone, item.embedded))
        return "embedded payload differs from standalone";
    return NULL;
}

static const char *label(Payload p, const char *name)
{
    for (size_t i = 0; i < p.count; ++i)
        if (!strcmp(p.packages[i].name, name))
            return p.packages[i].label;
    return NULL;
}

static bool only_addition(Payload before, Payload after)
{
    const char *added = label(after, "ruler");
    if (!added || strcmp(added, "lime") || after.count - 1 != before.count)
        return false;
    for (size_t i = 0; i < before.count; ++i) {
        Package old = before.packages[i];
        const char *current = label(after, old.name);
        if (!current || strcmp(current, old.label))
            return false;
    }
    return true;
}

const char *compare_release(Envelope base, Envelope control, Envelope candidate,
                            bool *time_changed)
{
    const char *error = unpack(base);
    if (error) return error;
    error = unpack(control);
    if (error) return error;
    if (!same_payload(base.standalone, control.standalone))
        return "control changed the payload";
    error = unpack(candidate);
    if (error) return error;

    Payload before = base.standalone, after = candidate.standalone;
    if (before.extra_fields || after.extra_fields)
        return "unexpected manifest fields";
    if (label(before, "ruler"))
        return "ruler already present";
    if (!only_addition(before, after))
        return "only ruler=lime may be added";
    if (!same_labels(before.held, after.held))
        return "held list changed";
    if (!same_labels(before.overlays, after.overlays))
        return "overlay selection changed";
    *time_changed = strcmp(base.time, control.time) != 0;
    return NULL;
}

Envelope example_base(void)
{
    static const Package packages[] = {{"canvas", "blue"}, {"brush", "amber"}};
    static const char *const held[] = {"canvas"};
    static const char *const overlays[] = {"shared", "tile"};
    Payload p = {packages, 2, {held, 1}, {overlays, 2}, "", false};
    return (Envelope){p, p, "early", false};
}

Envelope example_addition(void)
{
    static const Package packages[] = {
        {"canvas", "blue"}, {"brush", "amber"}, {"ruler", "lime"}
    };
    Payload p = example_base().standalone;
    p.packages = packages;
    p.count = 3;
    return (Envelope){p, p, "late", false};
}

#ifndef LAB_NO_MAIN
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--fault")))
        return 2;
    Envelope base = example_base(), control = base, candidate = example_addition();
    control.time = "later";
    if (argc == 2)
        candidate.embedded.trailing_space = " ";
    bool changed;
    const char *error = compare_release(base, control, candidate, &changed);
    if (error) {
        puts(error);
        return 1;
    }
    printf("control time changed=%s, addition=ruler:lime, payload matched\n",
           changed ? "True" : "False");
    return 0;
}
#endif
